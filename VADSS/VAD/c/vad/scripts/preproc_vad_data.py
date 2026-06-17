#!/usr/bin/python3
# -*- coding: utf-8 -*-
"""
VAD Data Preprocessing Script
从实际训练模型提取权重并生成测试数据
"""

import argparse
import csv
import os
import logging
import numpy as np
import torch
import torch.nn.functional as F
from pathlib import Path

# 导入模型定义（从 vadonnx_noFFTfixed.py）
# 如果文件在同一目录，直接导入；否则需要复制模型定义
try:
    from vadonnx_noFFTfixed import StreamingVADNet, StreamFeatureExtractorV2, LinearBNBlock
    IMPORT_SUCCESS = True
except ImportError:
    IMPORT_SUCCESS = False
    logging.warning("无法导入 vadonnx_noFFTfixed，将使用内嵌模型定义")

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s - %(levelname)s - %(message)s",
    datefmt="%Y-%m-%d %H:%M:%S",
    handlers=[logging.StreamHandler()]
)
logger = logging.getLogger(__name__)

SUPPORT_DATATYPE = {
    "float16": np.float16,
    "float32": np.float32,
    "int8": np.int8,
    "int16": np.int16
}

SUPPORT_FILE_FORMAT = ['bin', 'npy', 'csv', 'all']


# ==================== 内嵌模型定义（备用）====================
if not IMPORT_SUCCESS:
    class StreamFeatureExtractorV2(torch.nn.Module):
        def __init__(self, n_fft=80, hop_length=48):
            super().__init__()
            self.n_fft = n_fft
            self.hop_length = hop_length
            self.band_compress = torch.nn.Sequential(
                torch.nn.Linear(41, 20, bias=False),
                torch.nn.ReLU(inplace=True),
                torch.nn.Linear(20, 20, bias=False),
                torch.nn.ReLU(inplace=True),
                torch.nn.Linear(20, 16, bias=False),
            )
            self.window = torch.nn.Parameter(torch.hamming_window(n_fft), requires_grad=False)

        def forward(self, pcm_window):
            windowed = pcm_window * self.window
            fft_out = torch.fft.rfft(windowed, n=self.n_fft, dim=-1)
            mag = torch.abs(fft_out)
            log_mag = torch.log(mag + 1e-8)
            return self.band_compress(log_mag)

    class LinearBNBlock(torch.nn.Module):
        def __init__(self, in_dim, out_dim, dropout=0.0):
            super().__init__()
            self.linear = torch.nn.Linear(in_dim, out_dim)
            self.bn = torch.nn.BatchNorm1d(out_dim)
            self.relu = torch.nn.ReLU(inplace=True)
            self.dropout = torch.nn.Dropout(dropout) if dropout > 0 else torch.nn.Identity()

        def forward(self, x):
            x = self.linear(x)
            x = x.transpose(1, 2)
            x = self.bn(x)
            x = x.transpose(1, 2)
            x = self.relu(x)
            x = self.dropout(x)
            return x

    class StreamingVADNet(torch.nn.Module):
        def __init__(self, input_dim=16, num_classes=2, context_frames=8, hidden_dims=[24, 20], dropout=0.1):
            super().__init__()
            self.feature_extractor = StreamFeatureExtractorV2()
            self.context_frames = context_frames

            encoder_layers = []
            prev_dim = input_dim
            for i, h_dim in enumerate(hidden_dims):
                is_last = (i == len(hidden_layers) - 1)
                dp = dropout if not is_last else 0.0
                encoder_layers.append(LinearBNBlock(prev_dim, h_dim, dropout=dp))
                prev_dim = h_dim
            self.encoder = torch.nn.Sequential(*encoder_layers)
            self.encoder_out_dim = hidden_dims[-1]

            self.temporal_weights = torch.nn.Parameter(torch.ones(context_frames) / context_frames)

            self.classifier = torch.nn.Sequential(
                torch.nn.Linear(self.encoder_out_dim, 12),
                torch.nn.ReLU(inplace=True),
                torch.nn.Dropout(dropout),
                torch.nn.Linear(12, num_classes)
            )


# ==================== 工具函数 ====================
def make_dir_if_not_exists(path: str) -> None:
    """Create directory if not exists"""
    if not os.path.exists(path):
        os.makedirs(path)
        logger.info(f"Created directory: {path}")


def generate_hamming_window(n_fft: int) -> np.ndarray:
    """Generate Hamming window coefficients"""
    return np.hamming(n_fft).astype(np.float32)


def load_model_from_checkpoint(checkpoint_path: str) -> StreamingVADNet:
    """
    从训练好的 checkpoint 加载模型
    
    Args:
        checkpoint_path: 模型权重文件路径 (.pth)
    
    Returns:
        加载好权重的 StreamingVADNet 模型
    """
    logger.info(f"Loading model from {checkpoint_path}...")
    
    if not os.path.exists(checkpoint_path):
        raise FileNotFoundError(f"Checkpoint not found: {checkpoint_path}")
    
    # 加载 checkpoint
    checkpoint = torch.load(checkpoint_path, map_location='cpu', weights_only=True)
    
    # 创建模型（dropout=0 用于推理）
    model = StreamingVADNet(num_classes=2, dropout=0.0)
    
    # 处理可能的包装（如 DataParallel 或 包含 'model' 键的情况）
    if isinstance(checkpoint, dict):
        if 'model' in checkpoint:
            state_dict = checkpoint['model']
        elif 'state_dict' in checkpoint:
            state_dict = checkpoint['state_dict']
        else:
            state_dict = checkpoint
    else:
        state_dict = checkpoint
    
    # 移除可能的 'module.' 前缀（来自 DataParallel）
    new_state_dict = {}
    for k, v in state_dict.items():
        name = k.replace('module.', '') if k.startswith('module.') else k
        new_state_dict[name] = v
    
    # 加载权重
    model.load_state_dict(new_state_dict, strict=False)
    model.eval()
    
    logger.info("✅ Model loaded successfully")
    return model


def extract_band_compress_weights(model: StreamingVADNet) -> tuple:
    """
    从模型提取 BandCompress 三层权重
    
    Returns:
        (w1, w2, w3) numpy arrays
    """
    # 访问 Sequential 中的 Linear 层
    # band_compress: [Linear(41,20), ReLU, Linear(20,20), ReLU, Linear(20,16)]
    band_compress = model.feature_extractor.band_compress
    
    w1 = band_compress[0].weight.data.cpu().numpy()  # [20, 41]
    w2 = band_compress[2].weight.data.cpu().numpy()  # [20, 20]
    w3 = band_compress[4].weight.data.cpu().numpy()  # [16, 20]
    
    logger.info(f"Extracted weights:")
    logger.info(f"  w1: {w1.shape} (out=20, in=41)")
    logger.info(f"  w2: {w2.shape} (out=20, in=20)")
    logger.info(f"  w3: {w3.shape} (out=16, in=20)")
    
    return w1, w2, w3


def band_compress_weights_to_header(model: StreamingVADNet, output_dir: str) -> None:
    """
    从实际模型提取权重并保存为 C 头文件
    
    Args:
        model: 加载好的 StreamingVADNet 模型
        output_dir: 输出目录
    """
    logger.info("Extracting weights from trained model...")
    
    # 提取权重
    w1, w2, w3 = extract_band_compress_weights(model)
    
    # 保存为 numpy 文件（用于验证）
    np.save(os.path.join(output_dir, "band_compress_w1.npy"), w1)
    np.save(os.path.join(output_dir, "band_compress_w2.npy"), w2)
    np.save(os.path.join(output_dir, "band_compress_w3.npy"), w3)
    logger.info(f"✅ NumPy weights saved to {output_dir}")
    
    # 生成 C 头文件
    header_path = os.path.join(output_dir, "band_compress_weights.h")
    
    with open(header_path, "w") as f:
        f.write("/* Auto-generated BandCompress weights from trained model */\n")
        f.write(f"/* Generated from model: {model.__class__.__name__} */\n")
        f.write("#ifndef BAND_COMPRESS_WEIGHTS_H\n")
        f.write("#define BAND_COMPRESS_WEIGHTS_H\n\n")
        f.write("#include <stdint.h>\n\n")
        
        def write_array(name, arr, comment):
            f.write(f"/* {comment} */\n")
            f.write(f"static const float {name}[{arr.shape[0]}][{arr.shape[1]}] = {{\n")
            for i, row in enumerate(arr):
                vals = ", ".join([f"{x:.8f}f" for x in row])
                comma = "," if i < len(arr) - 1 else ""
                f.write(f"    {{{vals}}}{comma}\n")
            f.write("};\n\n")
        
        write_array("band_w1", w1, "Layer 1: [41] -> [20]")
        write_array("band_w2", w2, "Layer 2: [20] -> [20]")
        write_array("band_w3", w3, "Layer 3: [20] -> [16]")
        
        f.write("#endif /* BAND_COMPRESS_WEIGHTS_H */\n")
    
    logger.info(f"✅ C header saved: {header_path}")
    
    # 同时生成一个 C 源文件（某些编译器需要）
    impl_path = os.path.join(output_dir, "band_compress_weights.c")
    with open(impl_path, "w") as f:
        f.write("/* BandCompress weights implementation */\n")
        f.write('#include "band_compress_weights.h"\n\n')
        f.write("/* Weights are defined in header as static const */\n")
    
    logger.info(f"✅ Implementation file saved: {impl_path}")
    
    # 生成权重统计信息（用于验证）
    stats_path = os.path.join(output_dir, "weights_stats.txt")
    with open(stats_path, "w") as f:
        f.write("BandCompress Weights Statistics\n")
        f.write("=" * 50 + "\n\n")
        for name, w in [("w1", w1), ("w2", w2), ("w3", w3)]:
            f.write(f"{name}: shape {w.shape}\n")
            f.write(f"  min: {w.min():.6f}, max: {w.max():.6f}\n")
            f.write(f"  mean: {w.mean():.6f}, std: {w.std():.6f}\n")
            f.write(f"  abs_mean: {np.abs(w).mean():.6f}\n\n")
    logger.info(f"✅ Weight stats saved: {stats_path}")


def extract_all_weights_for_mcu(model: StreamingVADNet, output_dir: str) -> None:
    """
    提取所有可提取的权重（不仅限于 BandCompress）
    用于调试和验证
    """
    logger.info("Extracting all model weights...")
    
    all_weights = {}
    
    # 1. BandCompress 权重
    w1, w2, w3 = extract_band_compress_weights(model)
    all_weights['bandcompress'] = {'w1': w1, 'w2': w2, 'w3': w3}
    
    # 2. Encoder 权重（如果需要在MCU端运行encoder）
    encoder_weights = {}
    for i, block in enumerate(model.encoder):
        if hasattr(block, 'linear'):
            encoder_weights[f'encoder_{i}_weight'] = block.linear.weight.data.cpu().numpy()
            if block.linear.bias is not None:
                encoder_weights[f'encoder_{i}_bias'] = block.linear.bias.data.cpu().numpy()
    all_weights['encoder'] = encoder_weights
    
    # 3. Classifier 权重
    classifier_weights = {}
    for name, param in model.classifier.named_parameters():
        classifier_weights[name] = param.data.cpu().numpy()
    all_weights['classifier'] = classifier_weights
    
    # 4. Temporal weights
    all_weights['temporal'] = model.temporal_weights.data.cpu().numpy()
    
    # 保存所有权重
    np.savez(os.path.join(output_dir, "all_weights.npz"), **{
        k: v for k, v in all_weights.items() if isinstance(v, np.ndarray)
    })
    logger.info(f"✅ All weights saved to all_weights.npz")


def generate_test_features_from_model(
    model: StreamingVADNet,
    output_dir: str,
    num_samples: int,
    file_format: str,
    data_type: str
) -> None:
    """
    使用实际模型生成测试特征（而非随机数）
    可以传入真实音频或生成模拟音频通过模型得到特征
    
    Args:
        model: 加载好的模型
        num_samples: 样本数
        ...其他参数...
    """
    logger.info(f"Generating {num_samples} test features using model...")
    
    make_dir_if_not_exists(output_dir)
    
    # 创建子目录
    if file_format in ['bin', 'all']:
        bin_path = os.path.join(output_dir, "bin")
        make_dir_if_not_exists(bin_path)
    if file_format in ['npy', 'all']:
        npy_path = os.path.join(output_dir, "npy")
        make_dir_if_not_exists(npy_path)
    
    labels = [["sample", "label", "feature_file"]]
    
    # 获取 BandCompress 用于生成真实特征分布
    band_compress = model.feature_extractor.band_compress
    
    for i in range(num_samples):
        # 方法1：生成模拟的 log_mag 输入（41维）并通过 BandCompress
        # 模拟真实的频谱分布（高斯噪声 + 偏置）
        log_mag = np.random.randn(41).astype(np.float32) * 0.5 - 2.0  # 对数幅度通常是负值
        
        with torch.no_grad():
            log_mag_tensor = torch.from_numpy(log_mag).unsqueeze(0)  # [1, 41]
            feature = band_compress(log_mag_tensor).squeeze(0).numpy()  # [16]
        
        # 或者方法2：完全随机（与之前兼容）
        # feature = np.random.randn(16).astype(np.float32) * 0.5
        
        # 初始状态为零
        encoder_state = np.zeros((8, 20), dtype=np.float32)
        
        # 随机标签
        label = np.random.randint(0, 2)
        sample_name = f"sample_{i:05d}_{label}"
        
        # 保存
        if file_format in ['bin', 'all']:
            feature.astype(SUPPORT_DATATYPE[data_type]).tofile(
                os.path.join(bin_path, f"{sample_name}_feature.bin")
            )
            encoder_state.astype(SUPPORT_DATATYPE[data_type]).tofile(
                os.path.join(bin_path, f"{sample_name}_state.bin")
            )
        
        if file_format in ['npy', 'all']:
            np.save(os.path.join(npy_path, f"{sample_name}_feature.npy"), feature)
            np.save(os.path.join(npy_path, f"{sample_name}_state.npy"), encoder_state)
        
        labels.append([sample_name, label, f"{sample_name}_feature"])
        
        if (i + 1) % 100 == 0:
            logger.info(f"  Generated {i + 1}/{num_samples} samples")
    
    # 保存标签
    with open(os.path.join(output_dir, "labels.csv"), 'w', newline='') as f:
        writer = csv.writer(f)
        writer.writerows(labels)
    
    logger.info(f"✅ Generated {num_samples} test samples in {output_dir}")


def generate_streaming_test_data(output_dir: str, num_frames: int) -> None:
    """生成流式测试数据（保持不变）"""
    logger.info(f"Generating streaming test data ({num_frames} frames)...")
    
    make_dir_if_not_exists(output_dir)
    
    encoder_state = np.zeros((1, 8, 20), dtype=np.float32)
    streaming_data = []
    
    for frame_idx in range(num_frames):
        feature = np.random.randn(1, 16).astype(np.float32) * 0.5
        streaming_data.append({
            'frame_idx': frame_idx,
            'feature': feature.copy(),
            'encoder_state': encoder_state.copy()
        })
        new_frame = np.random.randn(1, 1, 20).astype(np.float32) * 0.3
        encoder_state = np.concatenate([encoder_state[:, 1:, :], new_frame], axis=1)
    
    np.savez(
        os.path.join(output_dir, "streaming_test_data.npz"),
        **{f"frame_{i}": d['feature'] for i, d in enumerate(streaming_data)}
    )
    np.savez(
        os.path.join(output_dir, "streaming_states.npz"),
        **{f"state_{i}": d['encoder_state'] for i, d in enumerate(streaming_data)}
    )
    
    logger.info(f"✅ Streaming test data saved: {output_dir}")


def generate_model_info(model: StreamingVADNet, output_dir: str) -> None:
    """生成模型信息文件"""
    info_path = os.path.join(output_dir, "model_info.txt")
    
    # 计算参数量
    total_params = sum(p.numel() for p in model.parameters())
    trainable_params = sum(p.numel() for p in model.parameters() if p.requires_grad)
    
    with open(info_path, "w") as f:
        f.write("=" * 60 + "\n")
        f.write("StreamingVAD Model Information\n")
        f.write("=" * 60 + "\n\n")
        
        f.write(f"Total parameters: {total_params:,}\n")
        f.write(f"Trainable parameters: {trainable_params:,}\n\n")
        
        f.write("Architecture:\n")
        f.write(f"  Feature Extractor: {model.feature_extractor}\n")
        f.write(f"  Encoder: {model.encoder}\n")
        f.write(f"  Classifier: {model.classifier}\n\n")
        
        f.write("Input/Output:\n")
        f.write("  Input feature: [batch, 16]\n")
        f.write("  Input state: [batch, 8, 20]\n")
        f.write("  Output logits: [batch, 2]\n")
        f.write("  Output state: [batch, 8, 20]\n")
    
    logger.info(f"✅ Model info saved: {info_path}")


def main():
    parser = argparse.ArgumentParser(
        description='从训练模型提取权重并生成MCU测试数据'
    )
    
    parser.add_argument(
        '--model_path',
        type=str,
        required=True,
        help='训练好的模型权重路径 (.pth 文件)'
    )
    
    parser.add_argument(
        '--output_dir',
        type=str,
        default='./vad_mcu_data',
        help='输出目录'
    )
    
    parser.add_argument(
        '--num_samples',
        type=int,
        default=100,
        help='生成的测试样本数'
    )
    
    parser.add_argument(
        '--file_format',
        type=str,
        default='all',
        choices=SUPPORT_FILE_FORMAT,
        help='测试数据格式'
    )
    
    parser.add_argument(
        '--data_type',
        type=str,
        default='float32',
        choices=SUPPORT_DATATYPE.keys(),
        help='二进制数据类型'
    )
    
    parser.add_argument(
        '--extract_all',
        action='store_true',
        help='提取所有权重（用于调试）'
    )
    
    args = parser.parse_args()
    
    logger.info("=" * 60)
    logger.info("VAD MCU Data Preparation Script")
    logger.info("=" * 60)
    
    # 创建输出目录
    make_dir_if_not_exists(args.output_dir)
    
    # 1. 加载模型
    model = load_model_from_checkpoint(args.model_path)
    
    # 2. 生成权重头文件（从实际模型提取）
    band_compress_weights_to_header(model, args.output_dir)
    
    # 3. 可选：提取所有权重
    if args.extract_all:
        extract_all_weights_for_mcu(model, args.output_dir)
    
    # 4. 生成测试数据（使用模型的 BandCompress 生成真实分布的特征）
    generate_test_features_from_model(
        model=model,
        output_dir=os.path.join(args.output_dir, "test_samples"),
        num_samples=args.num_samples,
        file_format=args.file_format,
        data_type=args.data_type
    )
    
    # 5. 生成流式测试数据
    generate_streaming_test_data(
        output_dir=os.path.join(args.output_dir, "streaming"),
        num_frames=50
    )
    
    # 6. 生成模型信息
    generate_model_info(model, args.output_dir)
    
    logger.info("=" * 60)
    logger.info("✅ All done!")
    logger.info("=" * 60)
    logger.info(f"\n输出目录: {os.path.abspath(args.output_dir)}")
    logger.info("\n生成的文件:")
    logger.info(f"  - 权重头文件: band_compress_weights.h")
    logger.info(f"  - 权重数据: band_compress_w*.npy")
    logger.info(f"  - 测试样本: test_samples/")
    logger.info(f"  - 流式数据: streaming/")
    logger.info(f"  - 模型信息: model_info.txt")
    if args.extract_all:
        logger.info(f"  - 完整权重: all_weights.npz")


if __name__ == "__main__":
    main()