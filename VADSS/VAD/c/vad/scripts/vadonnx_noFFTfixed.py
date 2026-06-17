#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
export_vad_onnx_fixed.py - 修复 MindSpore Lite 转换问题
关键修改：避免 torch.roll，使用显式索引，消除动态形状
"""

import torch
import torch.nn as nn
import torch.nn.functional as F
import numpy as np
import os
import argparse


# ==================== 模型定义（与训练代码一致）====================

class StreamFeatureExtractorV2(nn.Module):
    def __init__(self, n_fft=80, hop_length=48):
        super().__init__()
        self.n_fft = n_fft
        self.hop_length = hop_length
        self.band_compress = nn.Sequential(
            nn.Linear(41, 20, bias=False),
            nn.ReLU(inplace=True),
            nn.Linear(20, 20, bias=False),
            nn.ReLU(inplace=True),
            nn.Linear(20, 16, bias=False),
        )
        self.window = nn.Parameter(torch.hamming_window(n_fft), requires_grad=False)

    def forward(self, pcm_window):
        windowed = pcm_window * self.window
        fft_out = torch.fft.rfft(windowed, n=self.n_fft, dim=-1)
        mag = torch.abs(fft_out)
        log_mag = torch.log(mag + 1e-8)
        return self.band_compress(log_mag)


class LinearBNBlock(nn.Module):
    def __init__(self, in_dim, out_dim, dropout=0.0):
        super().__init__()
        self.linear = nn.Linear(in_dim, out_dim)
        self.bn = nn.BatchNorm1d(out_dim)
        self.relu = nn.ReLU(inplace=True)
        self.dropout = nn.Dropout(dropout) if dropout > 0 else nn.Identity()

    def forward(self, x):
        x = self.linear(x)
        x = x.transpose(1, 2)
        x = self.bn(x)
        x = x.transpose(1, 2)
        x = self.relu(x)
        x = self.dropout(x)
        return x


class StreamingVADNet(nn.Module):
    def __init__(self, input_dim=16, num_classes=2, context_frames=8, hidden_dims=[24, 20], dropout=0.1):
        super().__init__()
        self.feature_extractor = StreamFeatureExtractorV2()
        self.context_frames = context_frames

        encoder_layers = []
        prev_dim = input_dim
        for i, h_dim in enumerate(hidden_dims):
            is_last = (i == len(hidden_dims) - 1)
            dp = dropout if not is_last else 0.0
            encoder_layers.append(LinearBNBlock(prev_dim, h_dim, dropout=dp))
            prev_dim = h_dim
        self.encoder = nn.Sequential(*encoder_layers)
        self.encoder_out_dim = hidden_dims[-1]

        self.temporal_weights = nn.Parameter(torch.ones(context_frames) / context_frames)

        self.classifier = nn.Sequential(
            nn.Linear(self.encoder_out_dim, 12),
            nn.ReLU(inplace=True),
            nn.Dropout(dropout),
            nn.Linear(12, num_classes)
        )




class StreamingVADLightFixed(nn.Module):
    """
    修复版：输入输出维度与MCU对齐
    - 输入 feature: [B, 16] (MCU直接提供16维特征)
    - 输入 encoder_state: [B, 8, 20]
    - 输出 logits: [B, 2]
    - 输出 new_encoder_state: [B, 8, 20]
    """

    def __init__(self, original_model):
        super().__init__()
        self.encoder = original_model.encoder
        self.classifier = original_model.classifier
        self.temporal_weights = original_model.temporal_weights
        self.context_frames = 8
        self.encoder_dim = 20

    def forward(self, feature, encoder_state):
        """
        Args:
            feature: [B, 16] - 当前帧特征 (MCU提供，无时间维)
            encoder_state: [B, 8, 20] - 历史状态
        Returns:
            logits: [B, 2]
            new_encoder_state: [B, 8, 20]
        """
        batch_size = feature.shape[0]

        # 1. 增加时间维度供encoder处理 [B,16] -> [B,1,16]
        feature_t = feature.unsqueeze(1)

        # 2. Encoder 处理当前帧 -> [B, 1, 20]
        encoded = self.encoder(feature_t)

        # 3. 更新状态：丢弃第0帧，追加新帧
        # 切片前7帧 [B, 7, 20]
        state_front = encoder_state[:, :self.context_frames - 1, :]

        # 新帧 [B, 1, 20] -> 与state_front拼接
        new_encoder_state = torch.cat([state_front, encoded], dim=1)  # [B, 8, 20]

        # 4. 时序加权 [B, 8, 20] -> [B, 1, 20]
        weights = F.softmax(self.temporal_weights, dim=0).view(1, -1, 1)  # [1, 8, 1]
        context = (new_encoder_state * weights).sum(dim=1, keepdim=True)  # [B, 1, 20]

        # 5. 分类 [B, 1, 20] -> [B, 2]
        logits = self.classifier(context).squeeze(1)  # 去掉时间维

        return logits, new_encoder_state


def export_lightweight_onnx_fixed(model, output_path):
    """
    导出真实INT8 ONNX模型
    """
    model.eval()

    # 关键：确保模型已转换为真实INT8（如果加载的是QAT checkpoint）
    # 如果 model 已经是 quantized model，这行不会报错；如果是fake quant，这行会转换
    torch.quantization.convert(model, inplace=True)

    light_model = StreamingVADLightFixed(model)
    light_model.eval()

    # 修改：dummy input 与 MCU 维度对齐 [B, 16] 和 [B, 8, 20]
    dummy_feature = torch.randn(1, 16)  # [batch, feature_dim]
    dummy_state = torch.zeros(1, 8, 20)  # [batch, context, encoder_dim]


    torch.onnx.export(
        light_model,
        (dummy_feature, dummy_state),
        output_path,
        export_params=True,
        opset_version=11,
        do_constant_folding=True,
        input_names=['feature', 'encoder_state'],
        output_names=['logits', 'new_encoder_state']
        # 删除 dynamic_axes 参数，让 batch 维度固定为 1
    )

    print(f"✅ INT8 ONNX exported: {output_path}")

    # 验证
    try:
        import onnx
        onnx_model = onnx.load(output_path)
        onnx.checker.check_model(onnx_model)
        print("✅ ONNX validation passed")

        # 打印输入输出形状确认
        for input in onnx_model.graph.input:
            dims = [d.dim_value if d.dim_value else d.dim_param for d in input.type.tensor_type.shape.dim]
            print(f"  Input: {input.name}, Shape: {dims}")
        for output in onnx_model.graph.output:
            dims = [d.dim_value if d.dim_value else d.dim_param for d in output.type.tensor_type.shape.dim]
            print(f"  Output: {output.name}, Shape: {dims}")

    except Exception as e:
        print(f"⚠️  Validation warning: {e}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--weights', type=str, default='C:\\Users\\杨二\\Desktop\\best_qat.pth')
    parser.add_argument('--output_dir', type=str, default='./onnx_export')

    args = parser.parse_args()
    os.makedirs(args.output_dir, exist_ok=True)

    # 加载模型
    print(f"Loading from {args.weights}...")
    checkpoint = torch.load(args.weights, map_location='cpu', weights_only=True)

    model = StreamingVADNet(num_classes=2, dropout=0.0)
    if isinstance(checkpoint, dict) and 'model' in checkpoint:
        checkpoint = checkpoint['model']
    model.load_state_dict(checkpoint, strict=False)

    # 确保模型处于 eval 模式
    model.eval()

    print("✅ Model loaded, converting to INT8...")

    # 导出修复版 ONNX
    export_lightweight_onnx_fixed(model, os.path.join(args.output_dir, "vad_int8_mcu.onnx"))

    # 提取权重（此时 band_compress 权重也应该是量化后的 int8 或 fp32 缩放版）
    extract_weights_for_mcu(model, args.output_dir)

    print(f"\n✨ Done! Output: {os.path.abspath(args.output_dir)}")
    print("\n⚠️  下一步：使用 MindSpore Lite converter 转换时，请确保指定 --inputDataType=INT8 --outputDataType=INT8")





def extract_weights_for_mcu(model, output_dir):
    """提取 BandCompress 权重"""
    w1 = model.feature_extractor.band_compress[0].weight.data.numpy()
    w2 = model.feature_extractor.band_compress[2].weight.data.numpy()
    w3 = model.feature_extractor.band_compress[4].weight.data.numpy()

    np.save(os.path.join(output_dir, "band_compress_w1.npy"), w1)
    np.save(os.path.join(output_dir, "band_compress_w2.npy"), w2)
    np.save(os.path.join(output_dir, "band_compress_w3.npy"), w3)

    # 生成 C 头文件
    with open(os.path.join(output_dir, "band_compress_weights.h"), "w") as f:
        f.write("/* Auto-generated weights */\n")
        f.write("#ifndef BAND_COMPRESS_WEIGHTS_H\n#define BAND_COMPRESS_WEIGHTS_H\n\n")

        def write_array(name, arr):
            f.write(f"const float {name}[{arr.shape[0]}][{arr.shape[1]}] = {{\n")
            for i, row in enumerate(arr):
                vals = ", ".join([f"{x:.8f}f" for x in row])
                comma = "," if i < len(arr) - 1 else ""
                f.write(f"    {{{vals}}}{comma}\n")
            f.write("};\n\n")

        write_array("band_w1", w1)
        write_array("band_w2", w2)
        write_array("band_w3", w3)
        f.write("#endif\n")

    print(f"✅ Weights extracted to {output_dir}")





if __name__ == "__main__":
    main()