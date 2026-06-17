
#!/usr/bin/env python3
"""
build_binary_vad_dataset_v5.py
基于AISHELL-1 + UrbanSound8K构建二分类VAD数据集（WS63部署优化版 - 纯净标签版）

核心改进：
- 标签生成与噪声混合完全解耦：所有语音块的标签基于纯净语音能量，不受后续加噪影响
- 重叠块：两个纯净语音标签取逻辑或
- 噪声/静音块标签置0

适配修改：默认采样率设为 9689 Hz，与硬件实测一致。
"""

import os
import argparse
import random
import numpy as np
import soundfile as sf
import librosa
from tqdm import tqdm
from scipy.ndimage import median_filter, binary_fill_holes
import torch
import torch.backends.cudnn as cudnn
import pandas as pd
from pathlib import Path


def setup_seed(seed):
    random.seed(seed)
    np.random.seed(seed)
    torch.manual_seed(seed)
    torch.cuda.manual_seed_all(seed)
    cudnn.deterministic = True
    cudnn.benchmark = False


class UrbanSound8KLoader:
    """加载UrbanSound8K，所有音频统一作为噪声池，不区分类别"""

    def __init__(self, urbansound_root, target_sr=9689, use_folds=None):
        self.root = urbansound_root
        self.target_sr = target_sr
        if use_folds is None:
            use_folds = list(range(1, 11))
        self.use_folds = use_folds
        self.noise_clips = []          # 统一噪声池

        csv_paths = [
            os.path.join(urbansound_root, 'metadata', 'UrbanSound8K.csv'),
            os.path.join(urbansound_root, 'UrbanSound8K.csv'),
            os.path.join(urbansound_root, 'audio', 'metadata', 'UrbanSound8K.csv'),
        ]
        csv_found = None
        for csv_path in csv_paths:
            if os.path.exists(csv_path):
                csv_found = csv_path
                break

        if csv_found:
            print(f"Found metadata: {csv_found}")
            self._load_from_csv(csv_found)
        else:
            print("No CSV found, scanning fold directories directly...")
            self._load_from_folders()

        print(f"Loaded {len(self.noise_clips)} noise clips (target_sr={self.target_sr}Hz)")

    def _load_audio_file(self, filepath):
        try:
            audio, sr = sf.read(filepath)
            if len(audio.shape) > 1:
                audio = np.mean(audio, axis=1)
            if sr != self.target_sr:
                audio = librosa.resample(audio, orig_sr=sr, target_sr=self.target_sr)
            max_val = np.max(np.abs(audio))
            if max_val > 0:
                audio = audio / max_val * 0.5
            return np.array(audio, dtype=np.float32)
        except Exception:
            return None

    def _load_from_csv(self, csv_path):
        self.metadata = pd.read_csv(csv_path)
        for _, row in tqdm(self.metadata.iterrows(), total=len(self.metadata), desc="Loading from CSV"):
            if row['fold'] not in self.use_folds:
                continue
            filepath = os.path.join(self.root, 'audio', f"fold{row['fold']}", row['slice_file_name'])
            if not os.path.exists(filepath):
                filepath = os.path.join(self.root, f"fold{row['fold']}", row['slice_file_name'])
            if not os.path.exists(filepath):
                continue
            audio = self._load_audio_file(filepath)
            if audio is not None:
                self.noise_clips.append(audio)

    def _load_from_folders(self):
        for fold_num in self.use_folds:
            possible_paths = [
                os.path.join(self.root, f"fold{fold_num}"),
                os.path.join(self.root, 'audio', f"fold{fold_num}")
            ]
            fold_dir = None
            for p in possible_paths:
                if os.path.exists(p):
                    fold_dir = p
                    break
            if fold_dir is None:
                continue
            print(f"Loading from: {fold_dir}")
            wav_files = [f for f in os.listdir(fold_dir) if f.endswith('.wav')]
            for wav_file in tqdm(wav_files, desc=f"Loading fold{fold_num}", leave=False):
                filepath = os.path.join(fold_dir, wav_file)
                audio = self._load_audio_file(filepath)
                if audio is not None:
                    self.noise_clips.append(audio)

    def get_noise(self, class_id=None, strategy='random', directional_type=None):
        """忽略所有策略参数，直接从统一噪声池随机返回一个片段"""
        if not self.noise_clips:
            return None, None
        idx = random.randint(0, len(self.noise_clips) - 1)
        return self.noise_clips[idx], "urban_noise"

    def construct_noise_segment(self, target_samples, strategy='random', directional_type=None):
        segments = []
        collected = 0
        max_attempts = 20
        while collected < target_samples and max_attempts > 0:
            noise, _ = self.get_noise()           # 不传参数
            if noise is None:
                break
            noise = np.array(noise, dtype=np.float32)
            remaining = target_samples - collected
            if len(noise) > remaining:
                start = random.randint(0, len(noise) - remaining)
                noise = noise[start:start + remaining]
            segments.append(noise)
            collected += len(noise)
            max_attempts -= 1
        if not segments:
            return None
        full_noise = np.concatenate(segments)
        if len(full_noise) < target_samples:
            full_noise = np.tile(full_noise, int(np.ceil(target_samples / len(full_noise))))
        return np.array(full_noise[:target_samples], dtype=np.float32)


class BinaryVADBuilder:
    def __init__(self, aishell_root, output_root, urbansound_root=None, target_sr=9689,
                 frame_size=48, hop=48, seed=42):
        self.aishell_root = aishell_root
        self.output_root = output_root
        self.target_sr = target_sr
        self.frame_size = frame_size
        self.hop = hop
        self.seed = seed
        setup_seed(seed)
        self.noise_loader = None
        if urbansound_root and os.path.exists(urbansound_root):
            self.noise_loader = UrbanSound8KLoader(urbansound_root, target_sr)

        self.snr_schedule = {
            'early': {'range': (0, 10), 'prob': 0.3},
            'mid':   {'range': (0, 10),  'prob': 0.5},
            'late':  {'range': (0, 10), 'prob': 0.5},
            'extreme': {'range': (0, 5), 'prob': 0.5, 'force_noise': True,
                        'strategy': 'speech_like', 'directional': True}
        }

    @staticmethod
    def _labels_from_clean(audio, frame_size=80, hop=48):
        audio = np.asarray(audio, dtype=np.float32)
        pad_len = frame_size - hop  # 32
        audio = np.pad(audio, (pad_len, 0))  # 左侧补零，与特征提取对齐
        frames = librosa.util.frame(audio, frame_length=frame_size, hop_length=hop).T
        rms = np.sqrt(np.mean(frames ** 2, axis=1))
        threshold = max(np.max(rms) * 0.05, 1e-4)
        vad = (rms > threshold).astype(np.uint8)
        vad = median_filter(vad, size=3)
        vad = binary_fill_holes(vad).astype(np.uint8)
        return vad

    def _get_random_speech_clip(self, split, speakers, target_samples):
        """随机截取音频片段，失败返回None"""
        spk = random.choice(speakers)
        speaker_path = os.path.join(self.aishell_root, split, spk)
        if not os.path.isdir(speaker_path):
            return None, spk
        wav_files = [f for f in os.listdir(speaker_path) if f.endswith('.wav')]
        if not wav_files:
            return None, spk

        random.shuffle(wav_files)
        for wav in wav_files:
            try:
                filepath = os.path.join(speaker_path, wav)
                a, sr = sf.read(filepath)
                if sr != self.target_sr:
                    a = librosa.resample(a, orig_sr=sr, target_sr=self.target_sr)
                if len(a.shape) > 1:
                    a = np.mean(a, axis=1)
                a = np.array(a, dtype=np.float32)
                if len(a) < target_samples:
                    a = np.tile(a, int(np.ceil(target_samples / len(a))))
                start = random.randint(0, len(a) - target_samples)
                return a[start:start + target_samples], spk
            except Exception:
                continue
        return None, spk

    def add_environment_noise(self, audio, snr_db, strategy='random', directional_type=None):
        audio = np.array(audio, dtype=np.float32)
        if self.noise_loader is None:
            return audio, None
        target_samples = len(audio)
        if directional_type:
            noise = self.noise_loader.construct_noise_segment(
                target_samples, strategy='directional', directional_type=directional_type)
            noise_desc = f"directional_{directional_type}"
        else:
            noise = self.noise_loader.construct_noise_segment(target_samples, strategy=strategy)
            noise_desc = strategy
        if noise is None:
            return audio, None
        noise = np.array(noise, dtype=np.float32)
        signal_power = np.mean(audio ** 2) + 1e-10
        noise_power = np.mean(noise ** 2) + 1e-10
        if noise_power < 1e-10:
            return audio, None
        noise_scale = np.sqrt(signal_power / (noise_power * 10 ** (snr_db / 20)))
        noisy_audio = audio + noise * noise_scale
        noisy_audio = np.array(noisy_audio, dtype=np.float32)
        max_val = np.max(np.abs(noisy_audio))
        if max_val > 0.95:
            noisy_audio = noisy_audio / max_val * 0.95
        return noisy_audio, noise_desc

    def add_beamformed_residual_noise(self, speech_audio, labels, snr_db):
        """束成形残噪混合，返回混合音频和原始标签（标签不变）"""
        speech_audio = np.array(speech_audio, dtype=np.float32)
        labels = np.array(labels, dtype=np.uint8)
        if self.noise_loader is None:
            return speech_audio, labels, 'no_noise'
        target_samples = len(speech_audio)
        main_lobe_snr = random.uniform(10, 20)
        main_noise = self.noise_loader.construct_noise_segment(target_samples, strategy='stationary')
        if main_noise is not None:
            main_noise = np.array(main_noise, dtype=np.float32)
            signal_power = np.mean(speech_audio ** 2)
            main_noise_power = np.mean(main_noise ** 2) + 1e-10
            main_scale = np.sqrt(signal_power / (main_noise_power * 10 ** (main_lobe_snr / 20)))
            main_lobe = speech_audio + main_noise * main_scale
        else:
            main_lobe = speech_audio.copy()
        main_lobe = np.array(main_lobe, dtype=np.float32)

        side_lobe_type = random.choice(['target_direction', 'side_lobe_speech'])
        side_noise = self.noise_loader.construct_noise_segment(
            target_samples, strategy='directional', directional_type=side_lobe_type)
        if side_noise is None:
            return main_lobe, labels, 'beamformed_partial'
        side_noise = np.array(side_noise, dtype=np.float32)
        side_noise_power = np.mean(side_noise ** 2) + 1e-10
        signal_power = np.mean(speech_audio ** 2) + 1e-10
        side_lobe_attenuation = random.uniform(0.1, 0.3)
        side_scale = np.sqrt(signal_power / (side_noise_power * 10 ** (snr_db / 20)))
        side_scale *= side_lobe_attenuation
        mixture = main_lobe + side_noise * side_scale
        mixture = np.array(mixture, dtype=np.float32)
        max_val = np.max(np.abs(mixture))
        if max_val > 0.95:
            mixture = mixture / max_val * 0.95
        return mixture, labels, f'beamformed_{side_lobe_type}_snr{snr_db:.0f}'

    def build_split(self, split, num_streams, stream_duration,
                    single_prob=0.4, overlap_prob=0.4, silence_prob=0.2,
                    noise_prob=0.7, snr_stage='mid', beamformed_ratio=0.3):
        output_dir = os.path.join(self.output_root, split)
        os.makedirs(output_dir, exist_ok=True)
        split_path = os.path.join(self.aishell_root, split)
        speakers = [d for d in os.listdir(split_path)
                    if os.path.isdir(os.path.join(split_path, d))]
        if len(speakers) < 2:
            raise ValueError(f"Not enough speakers in {split}")

        snr_config = self.snr_schedule.get(snr_stage, self.snr_schedule['mid'])
        is_extreme = snr_stage == 'extreme'
        block_weights = [single_prob, overlap_prob, silence_prob * 0.5, silence_prob * 0.5]

        meta_path = os.path.join(output_dir, 'metadata.csv')
        with open(meta_path, 'w') as f:
            f.write('stream_id,type,speakers,snr_mix,snr_noise,noise_type,'
                    'beamformed,directional_type,num_frames,speech_ratio\n')

        pbar = tqdm(range(num_streams), desc=f'Generating {split}')
        success = 0

        for i in pbar:
            stream_id = f"{split}_{i:05d}"
            total_samples = int(stream_duration * self.target_sr)
            total_samples = (total_samples // self.hop) * self.hop

            audio_segments = []
            label_segments = []
            meta_types, meta_speakers, meta_snr_mix, meta_snr_noise = set(), set(), [], []
            meta_noise_types, meta_directional = set(), set()
            meta_beamformed = False
            current_samples = 0

            try:
                while current_samples < total_samples:
                    block_type = random.choices(
                        ['single', 'overlap', 'noise', 'silence'],
                        weights=block_weights, k=1)[0]

                    if block_type in ['single', 'overlap']:
                        block_len_sec = random.uniform(1.0, 2.5)
                    else:
                        block_len_sec = random.uniform(0.5, 1.5)

                    block_samples = (int(block_len_sec * self.target_sr) // self.hop) * self.hop
                    if current_samples + block_samples > total_samples:
                        block_samples = total_samples - current_samples
                    block_frames = block_samples // self.hop
                    if block_frames <= 0:
                        break

                    # ---------- 处理 single 块 ----------
                    if block_type == 'single':
                        clip, spk = self._get_random_speech_clip(split, speakers, block_samples)
                        if clip is not None:
                            # 基于纯净语音生成标签（加噪前）
                            clean_labels = self._labels_from_clean(clip, self.frame_size, self.hop)

                            # 可选：加噪，标签不变
                            if self.noise_loader and (is_extreme or random.random() < noise_prob):
                                snr_noise_val = random.uniform(*snr_config['range'])
                                if is_extreme and random.random() < beamformed_ratio:
                                    clip, _, nt = self.add_beamformed_residual_noise(
                                        clip, clean_labels, snr_noise_val)
                                    meta_beamformed = True
                                    meta_noise_types.add(nt)
                                else:
                                    clip, nt = self.add_environment_noise(
                                        clip, snr_noise_val,
                                        strategy=snr_config.get('strategy', 'random'))
                                    if nt:
                                        meta_noise_types.add(nt)
                                meta_snr_noise.append(f"{snr_noise_val:.1f}")

                            audio_segments.append(clip)
                            label_segments.append(clean_labels)    # <--- 使用纯净标签
                            meta_types.add('single')
                            meta_speakers.add(spk)
                        else:
                            # fallback：静音
                            audio_segments.append(np.zeros(block_samples, dtype=np.float32))
                            label_segments.append(np.zeros(block_frames, dtype=np.uint8))
                            meta_types.add('silence')

                    # ---------- 处理 overlap 块 ----------
                    elif block_type == 'overlap':
                        clip1, spk1 = self._get_random_speech_clip(split, speakers, block_samples)
                        clip2, spk2 = self._get_random_speech_clip(split, speakers, block_samples)
                        if clip1 is not None and clip2 is not None:
                            # 分别生成纯净标签，取逻辑或
                            labels1 = self._labels_from_clean(clip1, self.frame_size, self.hop)
                            labels2 = self._labels_from_clean(clip2, self.frame_size, self.hop)
                            clean_labels = (labels1 | labels2).astype(np.uint8)

                            # 混合语音
                            snr_mix = random.uniform(0, 10)
                            rms1 = np.sqrt(np.mean(clip1 ** 2)) + 1e-10
                            rms2 = np.sqrt(np.mean(clip2 ** 2)) + 1e-10
                            mixture = clip1 + clip2 * (rms1 / (rms2 * 10 ** (snr_mix / 20)))

                            # 可选：加背景噪声
                            if self.noise_loader and (is_extreme or random.random() < noise_prob):
                                snr_noise_val = random.uniform(*snr_config['range'])
                                mixture, nt = self.add_environment_noise(
                                    mixture, snr_noise_val, 'speech_like')
                                if nt:
                                    meta_noise_types.add(nt)
                                meta_snr_noise.append(f"{snr_noise_val:.1f}")

                            audio_segments.append(mixture)
                            label_segments.append(clean_labels)    # <--- 使用纯净标签的OR
                            meta_types.add('overlap')
                            meta_speakers.add(spk1)
                            meta_speakers.add(spk2)
                            meta_snr_mix.append(f"{snr_mix:.1f}")
                        else:
                            audio_segments.append(np.zeros(block_samples, dtype=np.float32))
                            label_segments.append(np.zeros(block_frames, dtype=np.uint8))
                            meta_types.add('silence')

                    # ---------- 处理 noise 块 ----------
                    elif block_type == 'noise':
                        if self.noise_loader:
                            noise_clip = self.noise_loader.construct_noise_segment(
                                block_samples, strategy='random')
                            if noise_clip is not None:
                                noise_clip = noise_clip / (np.max(np.abs(noise_clip)) + 1e-10) * 0.3
                                audio_segments.append(noise_clip)
                                label_segments.append(np.zeros(block_frames, dtype=np.uint8))
                                meta_types.add('silence')
                                meta_noise_types.add('pure_noise')
                                current_samples += block_samples
                                continue
                        # fallback
                        audio_segments.append(np.zeros(block_samples, dtype=np.float32))
                        label_segments.append(np.zeros(block_frames, dtype=np.uint8))
                        meta_types.add('silence')

                    # ---------- 处理 silence 块 ----------
                    else:
                        audio_segments.append(np.zeros(block_samples, dtype=np.float32))
                        label_segments.append(np.zeros(block_frames, dtype=np.uint8))
                        meta_types.add('silence')
                        meta_noise_types.add('pure_silence')

                    current_samples += block_samples

                if not audio_segments:
                    continue

                final_audio = np.concatenate(audio_segments)[:total_samples]
                final_labels = np.concatenate(label_segments)[:(total_samples // self.hop)]
                final_audio = np.array(final_audio, dtype=np.float32)
                final_labels = np.array(final_labels, dtype=np.uint8)

                type_str = 'overlap' if 'overlap' in meta_types else ('single' if 'single' in meta_types else 'silence')
                speakers_str = '+'.join(sorted(list(meta_speakers))) if meta_speakers else 'none'
                snr_mix_str = random.choice(meta_snr_mix) if meta_snr_mix else 'N/A'
                snr_noise_str = random.choice(meta_snr_noise) if meta_snr_noise else 'N/A'
                noise_type_str = ','.join(list(meta_noise_types)) if meta_noise_types else 'none'
                beamformed_str = 'true' if meta_beamformed else 'false'
                directional_str = ','.join(list(meta_directional)) if meta_directional else 'none'
                speech_ratio = np.mean(final_labels)

                sf.write(os.path.join(output_dir, f"{stream_id}.wav"), final_audio, self.target_sr)
                np.save(os.path.join(output_dir, f"{stream_id}.npy"), final_labels)

                with open(meta_path, 'a') as f:
                    f.write(f"{stream_id},{type_str},{speakers_str},{snr_mix_str},"
                            f"{snr_noise_str},{noise_type_str},{beamformed_str},"
                            f"{directional_str},{len(final_labels)},{speech_ratio:.3f}\n")
                    success += 1
                pbar.set_postfix({'speech%': f"{speech_ratio:.0%}"})

            except Exception as e:
                print(f"\nError in {stream_id}: {e}")
                continue

        print(f"\n{split} completed: {success}/{num_streams}")


def verify_binary_dataset(split_dir, hop=48):
    files = list(Path(split_dir).glob("*.wav"))
    if not files:
        return False
    total_frames, speech_frames = 0, 0
    for f in tqdm(files[:100], desc="Verifying"):
        try:
            labels = np.load(f.with_suffix('.npy'))
            total_frames += len(labels)
            speech_frames += np.sum(labels == 1)
        except:
            continue
    if total_frames > 0:
        ratio = speech_frames / total_frames
        print(f"\nVerification: {split_dir} | Speech: {ratio:.2%}, Silence: {1 - ratio:.2%}")


def main():
    parser = argparse.ArgumentParser(description='Build Binary VAD Dataset (Clean Label Version)')
    parser.add_argument('--aishell_dir', type=str, default=r'D:\ygt\sjj\data_aishell\wav')
    parser.add_argument('--urbansound_dir', type=str, default=r'D:\ygt\UrbanSound8K')
    parser.add_argument('--output_dir', type=str, default=r'D:\ygt\vadnoisyv5_9689')
    parser.add_argument('--target_sr', type=int, default=9689)   # 改为硬件实测采样率
    parser.add_argument('--frame_size', type=int, default=80)
    parser.add_argument('--hop', type=int, default=48)
    parser.add_argument('--num_train', type=int, default=20000)
    parser.add_argument('--num_dev', type=int, default=3000)
    parser.add_argument('--num_test', type=int, default=1000)
    parser.add_argument('--stream_duration', type=int, default=4)
    parser.add_argument('--single_prob', type=float, default=0.2)
    parser.add_argument('--overlap_prob', type=float, default=0.2)
    parser.add_argument('--noise_prob', type=float, default=0.5)
    parser.add_argument('--beamformed_ratio', type=float, default=0)
    parser.add_argument('--seed', type=int, default=42)
    args = parser.parse_args()

    builder = BinaryVADBuilder(
        aishell_root=args.aishell_dir, output_root=args.output_dir,
        urbansound_root=args.urbansound_dir, target_sr=args.target_sr,
        frame_size=args.frame_size, hop=args.hop, seed=args.seed
    )

    splits = [
        ('train', args.num_train, 'mid', 0.3),
        ('dev', args.num_dev, 'extreme', 0.5),
        ('test', args.num_test, 'extreme', 0.5)
    ]

    for split, num, stage, bf_ratio in splits:
        print(f"\n{'=' * 20} Generating {split} {'=' * 20}")
        builder.build_split(
            split=split, num_streams=num, stream_duration=args.stream_duration,
            single_prob=args.single_prob, overlap_prob=args.overlap_prob,
            silence_prob=1.0 - args.single_prob - args.overlap_prob,
            noise_prob=args.noise_prob, snr_stage=stage, beamformed_ratio=bf_ratio
        )

    verify_binary_dataset(os.path.join(args.output_dir, 'train'), args.hop)


if __name__ == '__main__':
    main()