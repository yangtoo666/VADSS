import os
os.environ["ORT_DISABLE_ARENA"] = "1"

import torch
import torch.nn as nn
import numpy as np
from pathlib import Path
import onnx
import onnxsim
import onnxoptimizer
from onnxruntime.quantization import (
    quantize_static, QuantFormat, QuantType,
    CalibrationDataReader, CalibrationMethod,
)
# ★ 从 CTV6newV2 导入
from CTV6newV2 import ConvTasNet, Conv1D_Block, Conv1D


def fuse_conv_relu_in_onnx(model_path, output_path=None):
    if output_path is None:
        output_path = model_path
    model = onnx.load(model_path)
    passes = ['fuse_conv_relu']
    try:
        optimized_model = onnxoptimizer.optimize(model, passes)
        onnx.save(optimized_model, output_path)
        print(f"✅ Conv+ReLU 融合完成: {output_path}")
    except Exception as e:
        # ReLU6 导出为 Clip，Sigmoid 导出为 Sigmoid，不会被融合，这是正常的
        print(f"⚠️ Conv+ReLU 融合跳过（模型含 ReLU6/Sigmoid，无标准 ReLU 可融合）")
        onnx.save(model, output_path)


# ==================== 分组卷积拆分类 ====================
class GroupConvSplit(nn.Module):
    def __init__(self, in_channels, out_channels, kernel_size, groups, stride=1, padding=0, dilation=1, bias=True):
        super().__init__()
        self.groups = groups
        self.in_channels_per_group = in_channels // groups
        self.out_channels_per_group = out_channels // groups
        self.convs = nn.ModuleList([
            nn.Conv1d(self.in_channels_per_group, self.out_channels_per_group,
                      kernel_size, stride=stride, padding=padding, dilation=dilation, groups=1, bias=bias)
            for _ in range(groups)
        ])

    def forward(self, x):
        x_splits = torch.split(x, self.in_channels_per_group, dim=1)
        y_splits = [conv(x_g) for conv, x_g in zip(self.convs, x_splits)]
        return torch.cat(y_splits, dim=1)

    @staticmethod
    def from_conv1d(conv1d_module):
        groups = conv1d_module.groups
        in_channels = conv1d_module.in_channels
        out_channels = conv1d_module.out_channels
        kernel_size = conv1d_module.kernel_size[0] if isinstance(conv1d_module.kernel_size, tuple) else conv1d_module.kernel_size
        stride = conv1d_module.stride[0] if isinstance(conv1d_module.stride, tuple) else conv1d_module.stride
        padding = conv1d_module.padding[0] if isinstance(conv1d_module.padding, tuple) else conv1d_module.padding
        dilation = conv1d_module.dilation[0] if isinstance(conv1d_module.dilation, tuple) else conv1d_module.dilation
        has_bias = conv1d_module.bias is not None
        gcs = GroupConvSplit(in_channels, out_channels, kernel_size, groups, stride, padding, dilation, has_bias)
        weight = conv1d_module.weight.data
        C_out_per_group = out_channels // groups
        for g in range(groups):
            gcs.convs[g].weight.data = weight[g * C_out_per_group:(g + 1) * C_out_per_group, :, :].clone()
            if has_bias:
                gcs.convs[g].bias.data = conv1d_module.bias.data[g * C_out_per_group:(g + 1) * C_out_per_group].clone()
        return gcs


def convert_model_for_quantization(model):
    replaced_count = 0
    depthwise_count = 0
    for name, module in model.named_modules():
        if isinstance(module, Conv1D_Block):
            if hasattr(module, 'conv1x1') and isinstance(module.conv1x1, (Conv1D, nn.Conv1d)):
                if module.conv1x1.groups > 1:
                    if module.conv1x1.groups == module.conv1x1.in_channels:
                        depthwise_count += 1
                    else:
                        print(f"  替换 {name}.conv1x1")
                        module.conv1x1 = GroupConvSplit.from_conv1d(module.conv1x1)
                        replaced_count += 1
            if hasattr(module, 'Sc_conv') and isinstance(module.Sc_conv, (Conv1D, nn.Conv1d)):
                if module.Sc_conv.groups > 1:
                    if module.Sc_conv.groups == module.Sc_conv.in_channels:
                        depthwise_count += 1
                    else:
                        print(f"  替换 {name}.Sc_conv")
                        module.Sc_conv = GroupConvSplit.from_conv1d(module.Sc_conv)
                        replaced_count += 1
    print(f"  统计: 替换 {replaced_count} 个, 保留深度卷积 {depthwise_count} 个")
    return model


def remove_dropout(module):
    for name, child in list(module.named_children()):
        if isinstance(child, torch.nn.Dropout):
            setattr(module, name, nn.Identity())
        else:
            remove_dropout(child)
    return module


# ==================== 配置 ====================
class ExportConfig:
    PTH_PATH = './checkpointonnormNEWv2/best_model.pth'
    
    N = 256; L = 16; B = 128; H = 256; P = 3; X = 7; R = 2
    NORM = "None"; CAUSAL = False
    INPUT_AUDIO_LENGTH = 4000

    # ★ 核心修改：因为是从头训练的 Sigmoid 模型，这里固定为 sigmoid
    ACTIVATE = "sigmoid"  

    ONNX_FP32_PATH = './conv_tasnet_sigmoid_fp32.onnx'
    ONNX_INT8_PATH = './conv_tasnet_sigmoid_int8_qdq.onnx'

    USE_REAL_DATA = True
    CALIB_DIR = r'C:\dataset\dev\mix'
    CALIB_NUM = 200
    RANDOM_CALIB_DIR = './calib_random'

    @classmethod
    def create_dirs(cls):
        os.makedirs(cls.RANDOM_CALIB_DIR, exist_ok=True)


def build_model(config):
    model = ConvTasNet(N=config.N, L=config.L, B=config.B, H=config.H, P=config.P,
                       X=config.X, R=config.R, norm=config.NORM, activate=config.ACTIVATE,
                       causal=config.CAUSAL, num_spks=2)
    
    if not os.path.exists(config.PTH_PATH):
        raise FileNotFoundError(f"Checkpoint not found: {config.PTH_PATH}")

    ckpt = torch.load(config.PTH_PATH, map_location='cpu')
    state = ckpt['model_state_dict'] if isinstance(ckpt, dict) and 'model_state_dict' in ckpt else ckpt
    
    # ★ 从头训练的模型，直接严格加载即可，无需任何键名映射！
    model.load_state_dict(state, strict=True)
    print(f"✅ 成功加载从头训练的 CTV6newV2 权重: {config.PTH_PATH}")
    return model


def export_fp32_onnx(model, onnx_path, config):
    print(f"[导出] 替换分组卷积...")
    converted_model = convert_model_for_quantization(model)
    converted_model = remove_dropout(converted_model)
    
    print(f"[导出] 保存 FP32 ONNX: {onnx_path}")
    dummy_input = torch.randn(1, 1, config.INPUT_AUDIO_LENGTH)
    torch.onnx.export(converted_model, dummy_input, onnx_path,
                      input_names=['input'], output_names=['est_s1', 'est_s2'],
                      opset_version=19, do_constant_folding=True)

    onnx_model = onnx.load(onnx_path)
    simplified, check = onnxsim.simplify(onnx_model)
    if check:
        onnx.save(simplified, onnx_path)

    # 尝试融合（ReLU6/Sigmoid 不会被融合，但不报错）
    fuse_conv_relu_in_onnx(onnx_path)
    print(f"✅ 导出成功: {onnx_path}")


def analyze_onnx_conv(model_path):
    model = onnx.load(model_path)
    qdq_count = sum(1 for n in model.graph.node if n.op_type in ('QuantizeLinear', 'DequantizeLinear'))
    conv_nodes = [n for n in model.graph.node if n.op_type == 'Conv']
    print(f"  模型: {os.path.basename(model_path)} | Conv: {len(conv_nodes)} | QDQ: {qdq_count}")


def generate_calibration_data_from_wavs(config):
    import torchaudio
    os.makedirs(config.RANDOM_CALIB_DIR, exist_ok=True)
    wav_files = list(Path(config.CALIB_DIR).glob('*.wav')) + list(Path(config.CALIB_DIR).glob('*.flac'))
    list_file = os.path.join(config.RANDOM_CALIB_DIR, 'calibration_list.txt')
    with open(list_file, 'w') as fout:
        collected = 0
        for wav_path in wav_files:
            if collected >= config.CALIB_NUM:
                break
            try:
                audio, sr = torchaudio.load(wav_path)
                if audio.shape[0] > 1: audio = audio.mean(dim=0, keepdim=True)
                if sr != 8000: audio = torchaudio.transforms.Resample(sr, 8000)(audio)
                if audio.shape[1] > config.INPUT_AUDIO_LENGTH:
                    audio = audio[:, :config.INPUT_AUDIO_LENGTH]
                else:
                    audio = torch.nn.functional.pad(audio, (0, config.INPUT_AUDIO_LENGTH - audio.shape[1]))
                peak = audio.abs().max()
                if peak > 1e-6: audio = audio / peak
                else: continue
                if not torch.isfinite(audio).all(): continue
                npy_path = os.path.join(config.RANDOM_CALIB_DIR, f'calib_{collected:04d}.npy')
                np.save(npy_path, audio.unsqueeze(1).numpy().astype(np.float32))
                fout.write(npy_path + '\n')
                collected += 1
            except Exception as e:
                pass
    print(f"生成校准数据 {collected} 条")
    return list_file


class ConvTasNetCalibrationDataReader(CalibrationDataReader):
    def __init__(self, calibration_list_file):
        with open(calibration_list_file, 'r') as f:
            self.files = [line.strip() for line in f if line.strip()]
        self.rewind()

    def get_next(self):
        try:
            return {'input': np.load(next(self.iter))}
        except StopIteration:
            return None

    def rewind(self):
        self.iter = iter(self.files)


def quantize_int8(fp32_path, int8_path, calib_list_file, config):
    print(f"\n[量化] 开始 INT8 静态量化: {os.path.basename(fp32_path)} → {os.path.basename(int8_path)}")
    preprocessed_path = fp32_path.replace('.onnx', '_preprocessed.onnx')
    try:
        from onnxruntime.quantization import preprocess as ort_preprocess
        ort_preprocess.preprocess_model(input_model_path=fp32_path, output_model_path=preprocessed_path)
        actual_input = preprocessed_path
    except Exception:
        actual_input = fp32_path

    quantize_static(
        model_input=actual_input,
        model_output=int8_path,
        calibration_data_reader=ConvTasNetCalibrationDataReader(calib_list_file),
        quant_format=QuantFormat.QDQ,
        activation_type=QuantType.QInt8,
        weight_type=QuantType.QInt8,
        per_channel=True,
        calibrate_method=CalibrationMethod.MinMax,
        op_types_to_quantize=['Conv', 'ConvTranspose'],
        extra_options={
            'ActivationSymmetric': True,
            'WeightSymmetric': True,
            'CalibMovingAverage': True,
            'EnableSubgraph': True,
            'ForceQuantizeNoInputCheck': True,
            'AddQDQNodeToSharedInitializer': True,
            'QDQOpTypePerChannelSupportToAxis': {'Conv': 0, 'ConvTranspose': 1},
        }
    )
    analyze_onnx_conv(int8_path)
    print(f"✅ 量化完成: {int8_path}")


def main():
    config = ExportConfig()
    config.create_dirs()

    # ==================== 导出 Sigmoid 模型 ====================
    print("\n" + "="*60)
    print("导出 从头训练的 Sigmoid Mask 模型 (内部块ReLU6 + Mask为Sigmoid)")
    print("="*60)
    model = build_model(config).cpu().eval()
    export_fp32_onnx(model, config.ONNX_FP32_PATH, config)

    # ==================== 量化 ====================
    print("\n" + "="*60)
    print("生成校准数据并量化")
    print("="*60)
    if config.USE_REAL_DATA and os.path.isdir(config.CALIB_DIR):
        calib_list = generate_calibration_data_from_wavs(config)
        quantize_int8(config.ONNX_FP32_PATH, config.ONNX_INT8_PATH, calib_list, config)
    else:
        print("⚠️ 未找到校准数据目录，跳过量化")

    print("\n" + "="*60)
    print("全部导出完成！")
    print(f"  FP32: {config.ONNX_FP32_PATH}")
    print(f"  INT8: {config.ONNX_INT8_PATH}")
    print("="*60)


if __name__ == '__main__':
    main()
