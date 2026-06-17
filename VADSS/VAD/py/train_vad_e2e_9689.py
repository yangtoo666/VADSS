import torch
import torch.nn as nn
import torch.nn.functional as F
import torch.optim as optim
from torch.utils.data import Dataset, DataLoader
import numpy as np
import os
import copy
from pathlib import Path
import warnings
from sklearn.metrics import f1_score, recall_score, precision_score, roc_auc_score

warnings.filterwarnings('ignore')


# ==================== 极致端到端 VAD 模型 ====================
class End2EndStreamingVAD(nn.Module):
    """
    极致的端到端 VAD：
    - 输入：80个原始PCM点 + 上一帧的状态
    - 输出：2个分类logits + 更新后的状态
    - 内部全是标准算子，torch.jit.trace 绝对不出错
    """

    def __init__(self, context_frames=10, hidden_dim=32):
        super().__init__()
        self.context_frames = context_frames
        self.hidden_dim = hidden_dim

        # 1. CNN特征提取：核大小=80，步长=80。输入[B,1,80]，输出[B,16,1]
        # 相当于16个学习出来的频域带通滤波器，取代了原来的时域手工特征
        self.cnn_feat = nn.Conv1d(in_channels=1, out_channels=16,
                                  kernel_size=80, stride=80, bias=False)

        # 2. Encoder：16 -> hidden_dim
        self.encoder = nn.Sequential(
            nn.Linear(16, hidden_dim),
            nn.ReLU(inplace=True)
        )

        # 3. 时序聚合：替代原来的 temporal_weights
        # Depthwise卷积，每个通道独立看 context_frames 长度的上下文
        self.temporal_conv = nn.Conv1d(
            in_channels=hidden_dim,
            out_channels=hidden_dim,
            kernel_size=context_frames,
            groups=hidden_dim,  # 关键：Depthwise
            bias=False
        )

        # 4. 分类器
        self.classifier = nn.Linear(hidden_dim, 2)

    def forward(self, pcm_80, state_in):
        """
        :param pcm_80:   [B, 80] 原始音频帧
        :param state_in: [B, context_frames, hidden_dim] 历史状态
        :return: logits [B, 2], state_out [B, context_frames, hidden_dim]
        """
        # --- 特征提取 ---
        x = pcm_80.unsqueeze(1)  # [B, 1, 80]
        feat = self.cnn_feat(x)  # [B, 16, 1]
        feat = torch.abs(feat).squeeze(-1)  # [B, 16] (取绝对值等效于包络/能量)

        # --- 编码 ---
        enc = self.encoder(feat)  # [B, hidden_dim]
        enc = enc.unsqueeze(1)  # [B, 1, hidden_dim]

        # --- 状态更新（滑动窗口的等价物，trace极其友好） ---
        # 丢掉最老的一帧，把新编码的一帧拼到末尾
        state_out = torch.cat([state_in[:, 1:, :], enc], dim=1)  # [B, C, H]

        # --- 时序聚合 ---
        ctx_in = state_out.transpose(1, 2)  # [B, H, C] (Conv1d需要通道在中间)
        ctx = self.temporal_conv(ctx_in)  # [B, H, 1]
        ctx = ctx.squeeze(-1)  # [B, H]

        # --- 分类 ---
        logits = self.classifier(ctx)  # [B, 2]
        return logits, state_out


# ==================== 数据集（保持不变）====================
class BinaryVADDataset(Dataset):
    def __init__(self, data_dir, segment_length=32016, sample_rate=8000, frame_size=48):
        self.data_dir = data_dir
        self.segment_length = segment_length
        self.frame_size = frame_size
        self.sample_rate = sample_rate
        if segment_length % frame_size != 0:
            segment_length = (segment_length // frame_size) * frame_size
        self.segment_length = segment_length
        self.num_frames = segment_length // frame_size
        self.file_list = sorted([str(f) for f in Path(data_dir).glob("*.wav")])

    def __len__(self):
        return len(self.file_list)

    def _load_audio(self, path):
        try:
            import torchaudio
            audio, sr = torchaudio.load(path)
            if sr != self.sample_rate:
                audio = torchaudio.transforms.Resample(sr, self.sample_rate)(audio)
            return audio.squeeze(0)
        except Exception as e:
            print(f"Error loading {path}: {e}")
            return torch.zeros(self.segment_length)

    def __getitem__(self, idx):
        audio_path = self.file_list[idx]
        audio = self._load_audio(audio_path)
        label_path = audio_path.replace('.wav', '.npy')
        try:
            labels = torch.from_numpy(np.load(label_path)).long()
            labels = torch.clamp(labels, 0, 1)
        except Exception as e:
            print(f"Warning: Failed to load label {label_path}: {e}")
            labels = torch.zeros(self.num_frames, dtype=torch.long)

        audio_len = len(audio)
        if audio_len > self.segment_length:
            max_frame_offset = (audio_len - self.segment_length) // self.frame_size
            start_frame = np.random.randint(0, max_frame_offset + 1)
            start = start_frame * self.frame_size
            audio = audio[start: start + self.segment_length]
            labels = labels[start_frame: start_frame + self.num_frames]
        elif audio_len < self.segment_length:
            audio = F.pad(audio, (0, self.segment_length - audio_len))

        if len(labels) > self.num_frames:
            labels = labels[:self.num_frames]
        elif len(labels) < self.num_frames:
            labels = F.pad(labels, (0, self.num_frames - len(labels)), value=0)

        return audio, labels


# ==================== 损失函数（保持不变）====================
class BinaryVADLoss(nn.Module):
    def __init__(self, gamma=2.0, alpha=None, label_smoothing=0.0):
        super().__init__()
        self.gamma = gamma
        self.alpha = alpha
        self.label_smoothing = label_smoothing

    def forward(self, logits, targets):
        logits_flat = logits.reshape(-1, 2)
        targets_flat = targets.reshape(-1)
        if self.label_smoothing > 0:
            n_classes = 2
            one_hot = F.one_hot(targets_flat, n_classes).float()
            one_hot = one_hot * (1 - self.label_smoothing) + self.label_smoothing / n_classes
            log_probs = F.log_softmax(logits_flat, dim=-1)
            ce_loss = -(one_hot * log_probs).sum(dim=-1)
        else:
            ce_loss = F.cross_entropy(logits_flat, targets_flat, reduction='none', weight=self.alpha)

        pt = torch.exp(-ce_loss)
        focal_loss = ((1 - pt) ** self.gamma) * ce_loss
        loss = focal_loss.mean()

        preds = logits.argmax(dim=-1)
        acc = (preds == targets).float().mean()
        speech_mask = (targets == 1)
        speech_recall = (preds[speech_mask] == 1).float().mean() if speech_mask.any() else torch.tensor(1.0)
        pred_speech_mask = (preds == 1)
        speech_precision = (targets[pred_speech_mask] == 1).float().mean() if pred_speech_mask.any() else torch.tensor(
            0.0)

        return loss, {
            'loss': loss.item(), 'accuracy': acc.item(),
            'speech_recall': speech_recall.item(), 'speech_precision': speech_precision.item(),
        }


# ==================== 训练引擎 ====================
class Trainer:
    def __init__(self, config):
        self.config = config
        self.device = config.DEVICE
        self.current_epoch = 0
        self.best_f1_speech = 0.0
        self.early_stop_counter = 0
        self.best_epoch = 0
        self.best_state_dict = None

        # 实例化纯端到端模型
        self.model = End2EndStreamingVAD(
            context_frames=config.CONTEXT_FRAMES,
            hidden_dim=config.HIDDEN_DIM
        ).to(self.device)

        default_weights = torch.tensor([1.0, 1.0])
        self.criterion = BinaryVADLoss(
            gamma=2.0, alpha=default_weights, label_smoothing=0.05
        ).to(self.device)

        self.optimizer = optim.AdamW(self.model.parameters(), lr=config.LR, weight_decay=config.WD)
        self.scheduler = optim.lr_scheduler.ReduceLROnPlateau(
            self.optimizer, patience=5, factor=0.5, mode='max'
        )
        self.warmup_epochs = 5

        num_params = sum(p.numel() for p in self.model.parameters() if p.requires_grad)
        print(f"Model parameters: {num_params} (Pure E2E Conv1d)")

    def _check_early_stopping(self, epoch, current_f1):
        if current_f1 > self.best_f1_speech + self.config.EARLY_STOPPING_MIN_DELTA:
            self.best_f1_speech = current_f1
            self.best_epoch = epoch
            self.early_stop_counter = 0
            self.best_state_dict = copy.deepcopy(self.model.state_dict())
            torch.save(self.model.state_dict(), os.path.join(self.config.CKPT_DIR, "best_early_stop.pth"))
            return False

        self.early_stop_counter += 1
        if self.early_stop_counter >= self.config.EARLY_STOPPING_PATIENCE:
            print(
                f"\nEarly stopping at epoch {epoch + 1}, best F1={self.best_f1_speech:.2%} (epoch {self.best_epoch + 1})")
            return True
        return False

    def save_deploy_model(self, path):
        m = copy.deepcopy(self.model).cpu()
        m.eval()
        try:
            dummy_pcm = torch.randn(1, 80)
            dummy_state = torch.zeros(1, m.context_frames, m.hidden_dim)
            traced = torch.jit.trace(m, (dummy_pcm, dummy_state))
            traced.save(path)
            print(f"Pure End-to-End Deploy model saved: {path}")
        except Exception as e:
            print(f"Trace failed: {e}")

    def _process_sequence(self, mix):
        """核心：模拟C端逐帧推理的逻辑，保证训练和部署数学绝对等价"""
        B = mix.size(0)
        num_frames = self.config.SEGMENT_LENGTH // 48

        # 补零：因为最后一帧取80个点会越界，需要补齐 80 - 48 = 32 个零
        mix_padded = F.pad(mix, (0, 32), value=0.0)

        state = torch.zeros(B, self.model.context_frames, self.model.hidden_dim).to(self.device)
        logits_list = []

        for i in range(num_frames):
            start = i * 48
            chunk = mix_padded[:, start: start + 80]  # [B, 80]
            frame_logit, state = self.model(chunk, state)
            # logits_list.append(frame_logit)
            logits_list.append(frame_logit.unsqueeze(1))

        return torch.cat(logits_list, dim=1)  # [B, T, 2]

    def train_epoch(self, dataloader, epoch):
        self.model.train()
        total_loss, total_acc, total_recall, n = 0, 0, 0, 0
        for mix, labels in dataloader:
            mix, labels = mix.to(self.device), labels.to(self.device)

            # 模拟流式滑动窗口获取 logits
            logits = self._process_sequence(mix)

            loss, metrics = self.criterion(logits, labels)
            self.optimizer.zero_grad()
            loss.backward()
            torch.nn.utils.clip_grad_norm_(self.model.parameters(), max_norm=1.0)
            self.optimizer.step()

            total_loss += metrics['loss']
            total_acc += metrics['accuracy']
            total_recall += metrics['speech_recall']
            n += 1
        return {'loss': total_loss / n, 'accuracy': total_acc / n, 'speech_recall': total_recall / n}

    @torch.no_grad()
    def validate(self, dataloader):
        self.model.eval()
        total_loss, total_acc, n = 0, 0, 0
        all_preds, all_labels, all_probs = [], [], []

        for mix, labels in dataloader:
            mix, labels = mix.to(self.device), labels.to(self.device)

            logits = self._process_sequence(mix)

            loss, metrics = self.criterion(logits, labels)
            total_loss += metrics['loss']
            total_acc += metrics['accuracy']
            n += 1

            preds = logits.argmax(dim=-1)
            probs = F.softmax(logits, dim=-1)[:, :, 1]
            all_preds.append(preds.reshape(-1).cpu().numpy())
            all_labels.append(labels.reshape(-1).cpu().numpy())
            all_probs.append(probs.reshape(-1).cpu().numpy())

        all_preds = np.concatenate(all_preds)
        all_labels = np.concatenate(all_labels)
        all_probs = np.concatenate(all_probs)

        f1_speech = f1_score(all_labels, all_preds, pos_label=1, average='binary')
        recall_speech = recall_score(all_labels, all_preds, pos_label=1)
        precision_speech = precision_score(all_labels, all_preds, pos_label=1)
        try:
            auc = roc_auc_score(all_labels, all_probs)
        except:
            auc = 0.0

        return {
            'loss': total_loss / n, 'accuracy': total_acc / n,
            'f1_speech': f1_speech, 'recall_speech': recall_speech,
            'precision_speech': precision_speech, 'auc': auc,
        }

    def train(self, train_loader, val_loader):
        print("Calculating binary class weights...")
        label_counts = torch.zeros(2)
        for i, (_, labels) in enumerate(train_loader):
            for c in range(2):
                label_counts[c] += (labels == c).sum().item()
            if i >= 30: break
        total = label_counts.sum()
        if total > 0 and (label_counts > 0).all():
            weights = total / (2 * label_counts + 1e-6)
            weights = weights / weights.mean()
            weights = torch.clamp(weights, 0.2, 5.0)
        else:
            weights = torch.tensor([1.0, 1.0])
        print(f"Class weights: {weights.tolist()}")
        self.criterion.alpha = weights.to(self.device)

        print(f"\nTraining {self.config.NUM_EPOCHS} epochs (warmup={self.warmup_epochs})")
        print("=" * 70)

        for epoch in range(self.current_epoch, self.config.NUM_EPOCHS):
            if epoch < self.warmup_epochs:
                lr_scale = (epoch + 1) / self.warmup_epochs
                for pg in self.optimizer.param_groups:
                    pg['lr'] = self.config.LR * lr_scale

            train_m = self.train_epoch(train_loader, epoch)
            val_m = self.validate(val_loader)

            print(f"Ep {epoch + 1:>3}/{self.config.NUM_EPOCHS} | "
                  f"Train Acc: {train_m['accuracy']:.2%} | Val Acc: {val_m['accuracy']:.2%} | "
                  f"F1(Speech): {val_m['f1_speech']:.2%} | Recall: {val_m['recall_speech']:.2%} | "
                  f"AUC: {val_m['auc']:.3f}")

            if not self._check_early_stopping(epoch, val_m['f1_speech']):
                self.scheduler.step(val_m['f1_speech'])
                if val_m['f1_speech'] > self.best_f1_speech:
                    self.best_f1_speech = val_m['f1_speech']
                    torch.save(self.model.state_dict(), os.path.join(self.config.CKPT_DIR, "best_float.pth"))
                    # 每次刷新最高分，自动导出一个端到端 .pt 供你测试
                    self.save_deploy_model(os.path.join(self.config.CKPT_DIR, "best_e2e_deploy.pt"))
                    print(f" >> New best E2E (F1: {self.best_f1_speech:.2%})")
            else:
                # 触发早停，恢复最优权重
                if self.best_state_dict is not None:
                    self.model.load_state_dict(self.best_state_dict)
                    self.save_deploy_model(os.path.join(self.config.CKPT_DIR, "final_e2e_deploy.pt"))
                break


# ==================== 配置 ====================
class Config:
    DEVICE = "cuda" if torch.cuda.is_available() else "cpu"
    CKPT_DIR = "./ckpt_vad_e2e_9689"
    NUM_EPOCHS = 100
    BATCH_SIZE = 8  # E2E 逐帧跑稍微慢点，可以适当调大 batch
    SEGMENT_LENGTH = 38736
    sample_rate = 9689
    LR = 5e-4  # Conv1d 收敛快，学习率可以比以前大一点
    WD = 1e-6
    DROPOUT = 0.0  # 小模型不用 Dropout
    EARLY_STOPPING_PATIENCE = 20
    EARLY_STOPPING_MIN_DELTA = 0.001
    # 推荐配置：上下文拉长到10帧(60ms)，隐藏层给到32，充分利用算力
    CONTEXT_FRAMES = 10
    HIDDEN_DIM = 32


def main():
    config = Config()
    os.makedirs(config.CKPT_DIR, exist_ok=True)
    data_root = "D:\\ygt\\vadnoisyv5_9689"  # 改成你的路径

    print(
        f"Pure E2E Mode | Context: {config.CONTEXT_FRAMES} ({config.CONTEXT_FRAMES * 6}ms), Hidden: {config.HIDDEN_DIM}")

    train_set = BinaryVADDataset(os.path.join(data_root, "train"), config.SEGMENT_LENGTH, sample_rate=config.sample_rate,
                                 frame_size=48)
    val_set = BinaryVADDataset(os.path.join(data_root, "dev"), config.SEGMENT_LENGTH, sample_rate=config.sample_rate,
                               frame_size=48)

    print(f"Train: {len(train_set)}, Val: {len(val_set)}")
    train_loader = DataLoader(train_set, config.BATCH_SIZE, shuffle=True, num_workers=4, pin_memory=True,
                              drop_last=True)
    val_loader = DataLoader(val_set, config.BATCH_SIZE, shuffle=False, num_workers=4)

    trainer = Trainer(config)
    trainer.train(train_loader, val_loader)


if __name__ == "__main__":
    main()
