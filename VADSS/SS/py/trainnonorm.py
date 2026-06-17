import torch
import torch.nn as nn
import torch.nn.functional as F
import torch.optim as optim
from torch.utils.data import Dataset, DataLoader
import numpy as np
import os
import time
import math  # ACosR需要用到math
from pathlib import Path
from typing import Tuple, Dict, List
import warnings
import torchaudio

warnings.filterwarnings('ignore')

# ==================== 导入模型 ====================
from CTV6newV2 import ConvTasNet as OriginalConvTasNet
# from ConvTasNet_Quant import ConvTasNetUltraLite

# ==================== ACosR 正则化 ====================
class CorrectACosR(nn.Module):
    """ ACosR 惩罚项：鼓励权重落在量化格点上，减轻后量化精度损失。 """
    def __init__(self, alpha: float = 0.005, bits: int = 8):
        super().__init__()
        self.alpha = alpha
        self.theta = (2 ** (bits - 1)) - 1  # 8bit -> 127

    def forward(self, model: nn.Module) -> torch.Tensor:
        total_loss = torch.tensor(0.0, device=next(model.parameters()).device)
        num_layers = 0
        for name, param in model.named_parameters():
            if 'weight' not in name or param.dim() < 2:
                continue
            if hasattr(model, 'get_submodule'):
                try:
                    mod = model.get_submodule('.'.join(name.split('.')[:-1]))
                    if (isinstance(mod, nn.Conv1d) and mod.kernel_size == (1,) and mod.in_channels == mod.out_channels and mod.groups == mod.in_channels):
                        continue
                except Exception:
                    pass


            acos_term = torch.abs(torch.cos(math.pi * self.theta * param))
            layer_loss = -self.alpha * acos_term.mean()
            total_loss += layer_loss
            num_layers += 1
        return total_loss / num_layers if num_layers > 0 else total_loss

# ==================== 配置管理 ====================

class Config:
    MODEL_TYPE = 'original'
    CHECKPOINT_DIR = "./checkpointonnormNEW"
    BEST_MODEL_PATH = os.path.join(CHECKPOINT_DIR, "best_model.pth")
    FINAL_MODEL_PATH = os.path.join(CHECKPOINT_DIR, "final_model.pth")
    
    BATCH_SIZE = 1
    NUM_EPOCHS = 300
    LEARNING_RATE = 1e-4
    WEIGHT_DECAY = 1e-6
    
    SAMPLE_RATE = 8000
    SEGMENT_LENGTH = 16000

    # 原始模型参数
    N_ORIG = 256; L_ORIG = 16; B_ORIG = 128; H_ORIG = 256
    P_ORIG = 3; X_ORIG = 7; R_ORIG = 2
    NORM_ORIG = "None"       # 核心修改：改为 "gn" (GroupNorm)
    # DROPOUT_ORIG = 0.2     # 核心修改：新增 Dropout 配置
    ACTIVATE_ORIG = "sigmoid"
    CAUSAL_ORIG = False

    # 轻量模型参数
    N_LITE = 512; L_LITE = 16; B_LITE = 128; H_LITE = 512
    P_LITE = 3; X_LITE = 8; R_LITE = 3
    PART_RATIO = 0.5; BOTTLENECK_RATIO = 2

    # ---- ACosR 配置 ----
    USE_ACOSR = True
    ACOSR_START_ALPHA = 0.0
    ACOSR_END_ALPHA = 0.005
    ACOSR_WARMUP_EPOCHS = 100
    # --------------------------

    PATIENCE = 20
    LR_SCHEDULER_PATIENCE = 10
    LR_SCHEDULER_FACTOR = 0.5
    WARMUP_EPOCHS = 20
    WARMUP_START_LR = 1e-5
    
    DEVICE = "cuda" if torch.cuda.is_available() else "cpu"

    @classmethod
    def create_dirs(cls):
        os.makedirs(cls.CHECKPOINT_DIR, exist_ok=True)

# ==================== 数据集 ====================
class SpeechEnhancementDataset(Dataset):
    def __init__(self, mix_dir: str, s1_dir: str, s2_dir: str, segment_length: int = 16384, sample_rate: int = 8000, istrain=None):
        self.mix_dir, self.s1_dir, self.s2_dir = mix_dir, s1_dir, s2_dir
        self.segment_length, self.sample_rate, self.istrain = segment_length, sample_rate, istrain
        self.file_list = self._scan_audio_files(mix_dir)
        if len(self.file_list) == 0:
            raise ValueError(f"No audio files found in {mix_dir}")

    def _scan_audio_files(self, directory: str) -> List[str]:
        if not os.path.exists(directory): return []
        return [str(f) for ext in {'.wav', '.flac', '.mp3', '.npy'} for f in Path(directory).glob(f"**/*{ext}")]

    def __len__(self): return len(self.file_list)

    def __getitem__(self, idx: int) -> Tuple[torch.Tensor, torch.Tensor, torch.Tensor]:
        mix_path = self.file_list[idx]
        fname = os.path.basename(mix_path)
        mix = torchaudio.load(os.path.join(self.mix_dir, fname))[0].squeeze(0)
        s1 = torchaudio.load(os.path.join(self.s1_dir, fname))[0].squeeze(0)
        s2 = torchaudio.load(os.path.join(self.s2_dir, fname))[0].squeeze(0)
        
        min_len = min(mix.shape[-1], s1.shape[-1], s2.shape[-1])
        if min_len > self.segment_length:
            start = np.random.randint(0, min_len - self.segment_length) if self.istrain else (min_len - self.segment_length) // 2
            mix, s1, s2 = mix[start:start+self.segment_length], s1[start:start+self.segment_length], s2[start:start+self.segment_length]
        else:
            mix = F.pad(mix, (0, self.segment_length - len(mix)))
            s1 = F.pad(s1, (0, self.segment_length - len(s1)))
            s2 = F.pad(s2, (0, self.segment_length - len(s2)))
        return mix, s1, s2

# ==================== 损失函数 ====================
class SISNRLoss(nn.Module):
    def __init__(self, eps=1e-8):
        super().__init__(); self.eps = eps
    def forward(self, est, ref):
        if est.dim() == 1: est, ref = est.unsqueeze(0), ref.unsqueeze(0)
        est_zm = est - est.mean(-1, keepdim=True); ref_zm = ref - ref.mean(-1, keepdim=True)
        alpha = (est_zm * ref_zm).sum(-1, keepdim=True) / (ref_zm ** 2).sum(-1, keepdim=True).add(self.eps)
        target = alpha * ref_zm; noise = est_zm - target
        sisnr = 10 * torch.log10((target ** 2).sum(-1) / (noise ** 2).sum(-1).add(self.eps))
        return -sisnr.mean(), {'sisnr': sisnr.mean().item()}

class PITSISNRLoss(nn.Module):
    def __init__(self, eps=1e-8):
        super().__init__(); self.sisnr = SISNRLoss(eps)
    def forward(self, e1, e2, r1, r2):
        la, sa = self.sisnr(e1, r1)[0] + self.sisnr(e2, r2)[0], (self.sisnr(e1, r1)[1]['sisnr'] + self.sisnr(e2, r2)[1]['sisnr']) / 2
        lb, sb = self.sisnr(e1, r2)[0] + self.sisnr(e2, r1)[0], (self.sisnr(e1, r2)[1]['sisnr'] + self.sisnr(e2, r1)[1]['sisnr']) / 2
        return (la, {'loss': la.item(), 'sisnr': sa}) if la < lb else (lb, {'loss': lb.item(), 'sisnr': sb})

# ==================== 训练引擎 ====================
class Trainer:
    def __init__(self, config: Config):
        self.config = config
        self.device = config.DEVICE
        self.model_type = config.MODEL_TYPE.lower()
        
        if self.model_type == 'original':
            self.model = OriginalConvTasNet(
                N=config.N_ORIG, L=config.L_ORIG, B=config.B_ORIG, H=config.H_ORIG,
                P=config.P_ORIG, X=config.X_ORIG, R=config.R_ORIG, norm=config.NORM_ORIG,
                num_spks=2, activate=config.ACTIVATE_ORIG, causal=config.CAUSAL_ORIG,
                # dropout=config.DROPOUT_ORIG  # 核心修改：传入 Dropout
            ).to(self.device)
        else:
            raise ValueError("Unknown MODEL_TYPE")
            
        print(f"[Model] {self.model_type} | Params: {sum(p.numel() for p in self.model.parameters()):,}")

        # 核心修改：初始化 ACosR
        self.acosr = CorrectACosR(alpha=config.ACOSR_START_ALPHA, bits=8).to(self.device) if config.USE_ACOSR else None
        
        self.optimizer = optim.AdamW(self.model.parameters(), lr=config.WARMUP_START_LR, weight_decay=config.WEIGHT_DECAY)
        self.scheduler = optim.lr_scheduler.ReduceLROnPlateau(self.optimizer, mode='max', factor=config.LR_SCHEDULER_FACTOR, patience=config.LR_SCHEDULER_PATIENCE)
        self.criterion = PITSISNRLoss()
        self.best_sisnr = float('-inf')
        self.patience_counter = 0
        self.current_epoch = 0

    def _align_signals(self, est, ref):
        min_len = min(est.shape[-1], ref.shape[-1])
        return est[..., :min_len], ref[..., :min_len]

    def _process_batch(self, batch_audio):
        if batch_audio.dim() == 2: batch_audio = batch_audio.unsqueeze(1)
        outputs = self.model(batch_audio)
        est_s1, est_s2 = outputs[0].squeeze(1) if outputs[0].dim() == 2 and outputs[0].size(1) == 1 else outputs[0], \
                         outputs[1].squeeze(1) if outputs[1].dim() == 2 and outputs[1].size(1) == 1 else outputs[1]
        return est_s1, est_s2

    def train_epoch(self, dataloader):
        self.model.train()
        
        # ACosR 动态 Warmup
        if self.acosr is not None:
            if self.current_epoch < self.config.ACOSR_WARMUP_EPOCHS:
                progress = self.current_epoch / max(1, self.config.ACOSR_WARMUP_EPOCHS)
                self.acosr.alpha = self.config.ACOSR_START_ALPHA + progress * (self.config.ACOSR_END_ALPHA - self.config.ACOSR_START_ALPHA)
            else:
                self.acosr.alpha = self.config.ACOSR_END_ALPHA

        total_loss, total_sisnr, num_batches = 0.0, 0.0, 0
        for batch_idx, (mix, s1, s2) in enumerate(dataloader):
            mix, s1, s2 = mix.to(self.device), s1.to(self.device), s2.to(self.device)
            est_s1, est_s2 = self._process_batch(mix)
            est_s1, s1 = self._align_signals(est_s1, s1)
            est_s2, s2 = self._align_signals(est_s2, s2)
            
            loss_sep, metrics = self.criterion(est_s1, est_s2, s1, s2)
            
            # 核心修改：叠加 ACosR 损失
            loss_acosr = self.acosr(self.model) if self.acosr else torch.tensor(0.0, device=self.device)
            loss = loss_sep + 0.2 * loss_acosr

            self.optimizer.zero_grad()
            loss.backward()
            torch.nn.utils.clip_grad_norm_(self.model.parameters(), max_norm=5)
            self.optimizer.step()

            total_loss += loss.item()
            total_sisnr += metrics['sisnr']
            num_batches += 1
            if (batch_idx + 1) % 50 == 0:
                print(f" Batch [{batch_idx + 1}/{len(dataloader)}] Loss: {loss.item():.4f}, SI-SNR: {metrics['sisnr']:.2f}dB")
        return {'loss': total_loss / num_batches, 'sisnr': total_sisnr / num_batches}

    @torch.no_grad()
    def validate(self, dataloader):
        self.model.eval()
        total_loss, total_sisnr, total_sisnri, num_batches = 0.0, 0.0, 0.0, 0
        for mix, s1, s2 in dataloader:
            mix, s1, s2 = mix.to(self.device), s1.to(self.device), s2.to(self.device)
            est_s1, est_s2 = self._process_batch(mix)
            est_s1, s1 = self._align_signals(est_s1, s1)
            est_s2, s2 = self._align_signals(est_s2, s2)
            loss, metrics = self.criterion(est_s1, est_s2, s1, s2)
            
            mix_s1, _ = self._align_signals(mix, s1)
            mix_s2, _ = self._align_signals(mix, s2)
            _, m1 = self.criterion.sisnr(mix_s1, s1)
            _, m2 = self.criterion.sisnr(mix_s2, s2)
            total_sisnri += (metrics['sisnr'] - (m1['sisnr'] + m2['sisnr']) / 2)
            total_loss += loss.item()
            total_sisnr += metrics['sisnr']
            num_batches += 1
        return {'loss': total_loss / num_batches, 'sisnr': total_sisnr / num_batches, 'sisnri': total_sisnri / num_batches}

    def save_checkpoint(self, is_best: bool = False):
        checkpoint = {
            'epoch': self.current_epoch, 'model_state_dict': self.model.state_dict(),
            'optimizer_state_dict': self.optimizer.state_dict(), 'scheduler_state_dict': self.scheduler.state_dict(),
            'best_sisnr': self.best_sisnr, 'config': {k: v for k, v in vars(self.config).items() if not k.startswith('_')}
        }
        torch.save(checkpoint, os.path.join(self.config.CHECKPOINT_DIR, "checkpoint_latest.pth"))
        if is_best:
            torch.save(checkpoint, self.config.BEST_MODEL_PATH)
            print(f" [Saved Best] SI-SNR: {self.best_sisnr:.2f}dB")

    def load_checkpoint(self, checkpoint_path: str):
        if not os.path.exists(checkpoint_path): return False
        ckpt = torch.load(checkpoint_path, map_location=self.device)
        self.model.load_state_dict(ckpt['model_state_dict'])
        self.optimizer.load_state_dict(ckpt['optimizer_state_dict'])
        for state in self.optimizer.state.values():
            for k, v in state.items():
                if isinstance(v, torch.Tensor): state[k] = v.to(self.device)
        self.scheduler.load_state_dict(ckpt['scheduler_state_dict'])
        self.best_sisnr = ckpt.get('best_sisnr', float('-inf'))
        self.current_epoch = ckpt['epoch'] + 1
        print(f"[Resume] Epoch {self.current_epoch}, Best: {self.best_sisnr:.2f}dB")
        return True

    def train(self, train_loader, val_loader):
        print(f"\n{'='*70}\nTraining with ACosR + GroupNorm + Dropout\n{'='*70}")
        for epoch in range(self.current_epoch, self.config.NUM_EPOCHS):
            self.current_epoch = epoch
            if epoch < self.config.WARMUP_EPOCHS:
                scale = epoch / max(1, self.config.WARMUP_EPOCHS - 1)
                lr = self.config.WARMUP_START_LR + scale * (self.config.LEARNING_RATE - self.config.WARMUP_START_LR)
                for p in self.optimizer.param_groups: p['lr'] = lr
            
            start = time.time()
            train_metrics = self.train_epoch(train_loader)
            val_metrics = self.validate(val_loader)
            if epoch >= self.config.WARMUP_EPOCHS: self.scheduler.step(val_metrics['sisnr'])
            
            print(f"Epoch [{epoch+1}] | Train SI-SNR: {train_metrics['sisnr']:.2f}dB | Valid SI-SNR: {val_metrics['sisnr']:.2f}dB, SI-SNRi: {val_metrics['sisnri']:.2f}dB")
            
            is_best = val_metrics['sisnr'] > self.best_sisnr
            if is_best: self.best_sisnr = val_metrics['sisnr']; self.patience_counter = 0
            else: self.patience_counter += 1
            self.save_checkpoint(is_best)
            if self.patience_counter >= self.config.PATIENCE: break

def main():
    config = Config()
    config.create_dirs()
    data_root = r"D:\ygt\aishell1-2mix"
    train_ds = SpeechEnhancementDataset(os.path.join(data_root, "train/mix"), os.path.join(data_root, "train/s1"), os.path.join(data_root, "train/s2"), config.SEGMENT_LENGTH, config.SAMPLE_RATE, True)
    val_ds = SpeechEnhancementDataset(os.path.join(data_root, "dev/mix"), os.path.join(data_root, "dev/s1"), os.path.join(data_root, "dev/s2"), config.SEGMENT_LENGTH, config.SAMPLE_RATE, False)
    train_loader = DataLoader(train_ds, batch_size=config.BATCH_SIZE, shuffle=True, num_workers=4, pin_memory=True, drop_last=True)
    val_loader = DataLoader(val_ds, batch_size=config.BATCH_SIZE, shuffle=False, num_workers=4, pin_memory=True)
    
    trainer = Trainer(config)
    ckpt_path = os.path.join(config.CHECKPOINT_DIR, "checkpoint_latest.pth")
    if os.path.exists(ckpt_path): trainer.load_checkpoint(ckpt_path)
    trainer.train(train_loader, val_loader)

if __name__ == "__main__":
    main()
