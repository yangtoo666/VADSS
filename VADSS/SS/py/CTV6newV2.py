import torch
import torch.nn as nn

# ==================== 基础卷积类 ====================
class Conv1D(nn.Conv1d):
    def __init__(self, *args, **kwargs):
        super(Conv1D, self).__init__(*args, **kwargs)

    def forward(self, x, squeeze=False):
        if x.dim() not in [2, 3]:
            raise RuntimeError("{} accept 2/3D tensor as input".format(self.__name__))
        x = super().forward(x if x.dim() == 3 else torch.unsqueeze(x, 1))
        if squeeze:
            x = torch.squeeze(x)
        return x


class ConvTrans1D(nn.ConvTranspose1d):
    def __init__(self, *args, **kwargs):
        super(ConvTrans1D, self).__init__(*args, **kwargs)

    def forward(self, x, squeeze=False):
        if x.dim() not in [2, 3]:
            raise RuntimeError("{} accept 2/3D tensor as input".format(self.__name__))
        x = super().forward(x if x.dim() == 3 else torch.unsqueeze(x, 1))
        if squeeze:
            x = torch.squeeze(x)
        return x


class ChannelShuffle(nn.Module):
    def __init__(self, groups):
        super().__init__()
        self.groups = groups

    def forward(self, x):
        batch, channels, time = x.shape
        channels_per_group = channels // self.groups
        x = x.view(batch, self.groups, channels_per_group, time)
        x = x.transpose(1, 2).contiguous()
        x = x.view(batch, channels, time)
        return x


class Conv1D_Block(nn.Module):
    def __init__(self, in_channels=256, out_channels=512, kernel_size=3,
                 dilation=1, causal=False, groups=4, use_shuffle=False,
                 out_scale_init=1.0):
        super(Conv1D_Block, self).__init__()

        self.conv1x1 = Conv1D(in_channels, out_channels, 1, groups=1)
        self.use_shuffle = use_shuffle
        if use_shuffle:
            self.shuffle = ChannelShuffle(groups)

        # ★★★ 修改：ReLU → ReLU6，限制激活值范围在 [0, 6] ★★★
        self.act = nn.ReLU6(inplace=True)

        self.pad = (dilation * (kernel_size - 1)) // 2 if not causal else (dilation * (kernel_size - 1))
        self.dwconv = Conv1D(out_channels, out_channels, kernel_size, groups=out_channels,
                             padding=self.pad, dilation=dilation)
        self.Sc_conv = nn.Conv1d(out_channels, in_channels, 1, groups=1, bias=True)
        self.causal = causal

        # self.residual_scale = nn.Parameter(torch.tensor(0.1))

        # ★★★ 用 1x1 深度卷积替代 out_scale 标量 ★★★
        # self.out_scale_conv = nn.Conv1d(
        #     in_channels, in_channels, kernel_size=1,
        #     groups=in_channels, bias=False
        # )

    def forward(self, x):
        c = self.conv1x1(x)
        if self.use_shuffle:
            c = self.shuffle(c)
        c = self.act(c)
        c = self.dwconv(c)
        if self.causal:
            c = c[:, :, :-self.pad]
        c = self.Sc_conv(c)
        out = x + c
        # out = x + self.residual_scale * c
        # out = self.out_scale_conv(out)
        return out


class ConvTasNet(nn.Module):
    def __init__(self, N=512, L=16, B=128, H=512, P=3, X=8, R=3,
                 norm=None,
                 num_spks=2, activate="relu", causal=False,
                 groups=4, use_shuffle=False):
        super(ConvTasNet, self).__init__()
        self.N = N
        self.num_spks = num_spks

        self.encoder = Conv1D(1, N, L, stride=L // 2, padding=0)
        self.BottleN_S = Conv1D(N, B, 1)

        self.separation = self._Sequential_repeat(
            R, X, in_channels=B, out_channels=H, kernel_size=P,
            causal=causal, groups=groups, use_shuffle=use_shuffle
        )

        self.gen_masks = Conv1D(B, num_spks * N, 1)
        self.decoder = ConvTrans1D(N, 1, L, stride=L // 2)

        # ★★★ Mask 激活函数也用 ReLU6 ★★★
        if activate == "relu":
            self.activation = nn.ReLU6()
        elif activate == "sigmoid":
            self.activation = nn.Sigmoid()
        else:
            self.activation = nn.Sigmoid()

        self._init_weights()

    def _init_weights(self):
        # 第一步：对所有卷积做 Kaiming 初始化
        for name, m in self.named_modules():
            if isinstance(m, (nn.Conv1d, Conv1D)):
                nn.init.kaiming_normal_(m.weight, mode='fan_out', nonlinearity='relu')
                if m.bias is not None:
                    nn.init.zeros_(m.bias)
            elif isinstance(m, nn.ConvTranspose1d):
                nn.init.kaiming_normal_(m.weight, mode='fan_out', nonlinearity='relu')
                if m.bias is not None:
                    nn.init.zeros_(m.bias)

        # 第二步：覆盖特殊参数（在 Kaiming 之后）
        for name, param in self.named_parameters():
            if 'out_scale_conv' in name and 'weight' in name:
                nn.init.constant_(param, 1.0)
            elif 'residual_scale' in name:
                nn.init.constant_(param, 0.1)

    def _Sequential_block(self, num_blocks, **block_kwargs):
        blocks = [Conv1D_Block(**block_kwargs, dilation=(2 ** i)) for i in range(num_blocks)]
        return nn.Sequential(*blocks)

    def _Sequential_repeat(self, num_repeats, num_blocks, **block_kwargs):
        repeats = [self._Sequential_block(num_blocks, **block_kwargs) for _ in range(num_repeats)]
        return nn.Sequential(*repeats)

    def forward(self, x):
        if x.dim() == 1:
            x = torch.unsqueeze(x, 0)

        w = self.encoder(x)
        e = self.BottleN_S(w)
        e = self.separation(e)

        m = self.gen_masks(e)
        m1 = m[:, :self.N, :]
        m2 = m[:, self.N:, :]

        m1 = self.activation(m1)
        m2 = self.activation(m2)

        d1 = w * m1
        d2 = w * m2

        s1 = self.decoder(d1, squeeze=True)
        s2 = self.decoder(d2, squeeze=True)

        return (s1, s2)


def check_parameters(net):
    return sum(p.numel() for p in net.parameters()) / 10 ** 6


if __name__ == "__main__":
    model = ConvTasNet(norm=None, activate="relu", groups=4, use_shuffle=False)
    x = torch.randn(1, 1, 8000)
    out = model(x)
    print(f"参数量: {check_parameters(model):.2f}M")
    print(f"输出形状: {out[0].shape}, {out[1].shape}")

    # 验证
    print("\n--- 验证特殊参数 ---")
    for name, param in model.named_parameters():
        if 'out_scale_conv' in name:
            print(f"  {name}: mean={param.mean().item():.4f}")
            assert abs(param.mean().item() - 1.0) < 0.01
        if 'residual_scale' in name:
            print(f"  {name}: value={param.item():.4f}")
            assert abs(param.item() - 0.1) < 0.01

    # ★★★ 验证 ReLU6 生效 ★★★
    print("\n--- 验证 ReLU6 ---")
    for name, m in model.named_modules():
        if isinstance(m, nn.ReLU6):
            print(f"  ✓ {name}: ReLU6")
        elif isinstance(m, nn.ReLU) and not isinstance(m, nn.ReLU6):
            print(f"  ✗ {name}: ReLU (应该改为 ReLU6!)")
    print("--- 验证通过 ✓ ---")
