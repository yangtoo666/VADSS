import torch
from train_vad6v5 import StreamingVADNet, Config

def export_onnx_streaming(checkpoint_path: str, onnx_path: str):
    device = "cpu"
    config = Config()
    model = StreamingVADNet(
        num_classes=2,
        hidden_dim=config.HIDDEN_DIM,                   # 24
        temporal_kernel_size=config.TEMPORAL_KERNEL_SIZE, # 3
        dropout=0.0                                     # 导出时关闭 dropout
    )

    state_dict = torch.load(checkpoint_path, map_location="cpu")
    model.load_state_dict(state_dict)
    model.to(device)
    model.eval()

    # 创建示例输入
    feature = torch.randn(1, 1, 16, device=device)        # [1, 1, 16]
    state_flat = torch.zeros(1, config.HIDDEN_DIM * (config.TEMPORAL_KERNEL_SIZE - 1), device=device)  # [1, 48]

    # 临时替换 forward
    original_forward = model.forward
    model.forward = model.inference_step_flat

    torch.onnx.export(
        model,
        (feature, state_flat),
        onnx_path,
        export_params=True,
        opset_version=12,
        do_constant_folding=True,
        input_names=['feature', 'state_in'],
        output_names=['logits', 'state_out'],
        dynamic_axes={
            'feature': {0: 'batch'},
            'state_in': {0: 'batch'},
            'logits': {0: 'batch'},
            'state_out': {0: 'batch'}
        }
    )
    model.forward = original_forward
    print(f"Streaming ONNX exported: {onnx_path}")

if __name__ == "__main__":
    ckpt = "./ckpt_vad_0507/best_early_stop.pth"
    out_onnx = "./vad_streaming_core.onnx"
    export_onnx_streaming(ckpt, out_onnx)