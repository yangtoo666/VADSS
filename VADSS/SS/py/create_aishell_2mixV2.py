#!/usr/bin/env python3
"""
create_aishell_2mix.py (终极修正版 v2)
基于AISHELL-1创建双说话人混合数据集

核心改进：
1. 【mask归一化】归一化仅基于 active_mask 标记的真实语音段
2. 【mask SNR】SNR 计算同样基于 active_mask
3. 【RMS归一化】混合前将两个源统一到相同RMS
4. 【防削波】同比例缩放，严格保持 mix == s1_gt + s2_gt
5. 【静音检测】防止静音段触发增益爆炸
6. 【异常熔断】防止 except 吞错误导致死循环
7. 【hash确定性】md5 替代不稳定内置 hash()
8. 【sf提速】soundfile 替代 librosa.load
9. 【路径修复】raw string 避免 Windows 转义警告

v2 新增：
10. 【50dB底噪剔除】RMS计算时忽略低于峰值50dB的底噪段，
    防止句尾静音/呼吸声稀释实际语音能量（参考工业界标配做法）
11. 【拒绝短句】原始音频不够目标时长直接丢弃，不再补零，
    避免 BatchNorm 统计量被零拉偏、浪费算力
"""

import os
import argparse
import random
import hashlib
import numpy as np
import soundfile as sf
import librosa
from tqdm import tqdm
import csv


class SilenceAudioError(Exception):
    """音频实质为静音或无效"""
    pass


class ShortAudioError(Exception):
    """音频长度不足目标时长，丢弃"""
    pass


def setup_seed(seed):
    """设置全局随机种子"""
    random.seed(seed)
    np.random.seed(seed)


def deterministic_hash(s):
    """确定性字符串哈希，替代不稳定的内置 hash()"""
    return int(hashlib.md5(s.encode()).hexdigest(), 16) & 0xFFFFFFFF


def find_all_wavs(root_dir):
    """递归收集目录下所有音频文件（兼容大小写后缀）"""
    wav_files = []
    for root, dirs, files in os.walk(root_dir):
        for f in files:
            if f.lower().endswith('.wav'):
                wav_files.append(os.path.join(root, f))
    return wav_files


def collect_speaker_files(aishell_split_dir):
    """收集每个说话人的音频路径"""
    speaker_files = {}
    if not os.path.isdir(aishell_split_dir):
        return speaker_files
    for speaker_dir in os.listdir(aishell_split_dir):
        speaker_path = os.path.join(aishell_split_dir, speaker_dir)
        if not os.path.isdir(speaker_path):
            continue
        wavs = find_all_wavs(speaker_path)
        if len(wavs) > 0:
            speaker_files[speaker_dir] = wavs
    return speaker_files


def load_audio_downsample(file_path, target_sr=8000):
    """加载音频并降采样（使用 soundfile，比 librosa.load 快约10倍）"""
    audio, orig_sr = sf.read(file_path, dtype='float32')
    if orig_sr == 16000 and target_sr == 8000:
        audio = audio[::2]  # 奈奎斯特允许，直接隔点采样
    elif orig_sr != target_sr:
        audio = librosa.resample(audio, orig_sr=orig_sr, target_sr=target_sr)
    return audio


# ==================== v2 改动 ①：拒绝短句，只做随机裁剪 ====================
def random_crop(audio, target_length):
    """
    从音频中随机裁剪 target_length 长度的片段
    如果音频不够长，抛出 ShortAudioError 丢弃该条
    """
    original_len = len(audio)
    if original_len == 0:
        raise SilenceAudioError("空音频")
    if original_len < target_length:
        raise ShortAudioError(
            f"音频长度 {original_len} < 目标 {target_length}，丢弃"
        )
    start = random.randint(0, original_len - target_length)
    return audio[start:start + target_length]


# ==================== v2 改动 ②：RMS 加入 50dB 底噪剔除 ====================
def normalize_rms(audio, target_dbfs):
    """
    归一化 RMS 到目标值

    v2 改进：剔除低于峰值 50dB 的底噪帧（静音段、呼吸声、句尾拖音），
    只拿真正的语音段算功率，防止底噪稀释导致能量被低估。
    这是语音信号处理的工业界标配做法。
    """
    target_power = 10 ** (target_dbfs / 10.0)

    energy = audio ** 2
    max_e = np.max(energy)

    # 核心新增：低于峰值 50dB 的帧视为底噪，不参与功率计算
    low_thres = max_e * (10 ** (-50.0 / 10.0))
    active_frame = energy >= low_thres

    if np.any(active_frame):
        current_power = np.mean(energy[active_frame])
    else:
        current_power = np.mean(energy)

    if current_power < 1e-6:
        raise SilenceAudioError("音频实质为静音，无法归一化")

    gain = np.sqrt(target_power / current_power)
    return audio * gain


def mix_signals(s1, s2, snr_db):
    """
    按 SNR 混合两个信号
    s1 为参考信号（能量基准），s2 为干扰信号（被缩放）

    v2 改进：同样使用 50dB 底噪剔除计算功率
    """
    # 参考信号功率（剔除底噪）
    energy_s1 = s1 ** 2
    max_e_s1 = np.max(energy_s1)
    low_thres_s1 = max_e_s1 * (10 ** (-50.0 / 10.0))
    active_s1 = energy_s1 >= low_thres_s1
    power_s1 = np.mean(energy_s1[active_s1]) if np.any(active_s1) else np.mean(energy_s1)

    if power_s1 < 1e-6:
        raise SilenceAudioError("参考信号功率过低")

    # 干扰信号功率（剔除底噪）
    energy_s2 = s2 ** 2
    max_e_s2 = np.max(energy_s2)
    low_thres_s2 = max_e_s2 * (10 ** (-50.0 / 10.0))
    active_s2 = energy_s2 >= low_thres_s2
    power_s2 = np.mean(energy_s2[active_s2]) if np.any(active_s2) else np.mean(energy_s2)

    if power_s2 < 1e-6:
        raise SilenceAudioError("干扰信号功率过低")

    # 根据 SNR 缩放干扰信号
    target_power_s2 = power_s1 / (10 ** (snr_db / 10.0))
    gain = np.sqrt(target_power_s2 / power_s2)
    s2_adjusted = s2 * gain
    mix = s1 + s2_adjusted
    return mix, s2_adjusted


def save_audio(filepath, audio, sr):
    """保存音频"""
    sf.write(filepath, audio, sr, subtype='PCM_16')


def generate_mixtures(
        speaker_files, output_dir, split_name,
        duration=4.0, target_sr=8000,
        snr_range=(0, 5), num_mixtures=10000,
        target_dbfs=-25.0, seed=42
):
    """生成混合数据集"""
    setup_seed(seed)

    mix_dir = os.path.join(output_dir, split_name, 'mix')
    s1_dir = os.path.join(output_dir, split_name, 's1')
    s2_dir = os.path.join(output_dir, split_name, 's2')
    for d in [mix_dir, s1_dir, s2_dir]:
        os.makedirs(d, exist_ok=True)

    metadata_file = os.path.join(output_dir, f'{split_name}_metadata.csv')
    fieldnames = [
        'mix_id', 'mix_path', 's1_path', 's2_path',
        's1_speaker', 's2_speaker', 'snr_db'
    ]

    speaker_ids = list(speaker_files.keys())
    if len(speaker_ids) < 2:
        raise ValueError(f"Split {split_name} 中说话人数量不足2个")

    target_samples = int(duration * target_sr)
    successful = 0
    fail_count = 0
    skip_short = 0
    MAX_FAILS = 100

    with open(metadata_file, 'w', newline='', encoding='utf-8') as csvfile:
        writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
        writer.writeheader()

        pbar = tqdm(total=num_mixtures, desc=f'Generating {split_name}')

        while successful < num_mixtures:
            # 1. 随机选择两个不同说话人和对应文件
            spk1, spk2 = random.sample(speaker_ids, 2)
            s1_file = random.choice(speaker_files[spk1])
            s2_file = random.choice(speaker_files[spk2])

            try:
                # 2. 加载音频
                s1_audio = load_audio_downsample(s1_file, target_sr)
                s2_audio = load_audio_downsample(s2_file, target_sr)

                # 3. v2 新增：拒绝短句，只随机裁剪
                #    不够 target_samples 的直接抛异常跳过，绝不补零
                s1_crop = random_crop(s1_audio, target_samples)
                s2_crop = random_crop(s2_audio, target_samples)

                # 4. 基于 50dB 底噪剔除归一化 RMS
                s1_norm = normalize_rms(s1_crop, target_dbfs)
                s2_norm = normalize_rms(s2_crop, target_dbfs)

                # 5. 随机 SNR + 随机角色交换
                snr = random.uniform(snr_range[0], snr_range[1])
                if random.random() < 0.5:
                    # s1 为能量基准，s2 被缩放到目标 SNR
                    mix, s2_final = mix_signals(s1_norm, s2_norm, snr)
                    s1_final = s1_norm
                else:
                    # s2 为能量基准，s1 被缩放到目标 SNR
                    mix, s1_final = mix_signals(s2_norm, s1_norm, snr)
                    s2_final = s2_norm

                # 6. 防削波归一化（同比例缩放，保持 mix == s1 + s2）
                max_amp = np.max(np.abs(mix))
                if max_amp > 0.99:
                    scale = 0.99 / max_amp
                    mix = mix * scale
                    s1_final = s1_final * scale
                    s2_final = s2_final * scale

                # 7. 保存
                mix_id = f"{split_name}_{successful + 1:06d}"
                save_audio(os.path.join(mix_dir, f"{mix_id}.wav"), mix, target_sr)
                save_audio(os.path.join(s1_dir, f"{mix_id}.wav"), s1_final, target_sr)
                save_audio(os.path.join(s2_dir, f"{mix_id}.wav"), s2_final, target_sr)

                writer.writerow({
                    'mix_id': mix_id,
                    'mix_path': os.path.join(split_name, 'mix', f"{mix_id}.wav"),
                    's1_path': os.path.join(split_name, 's1', f"{mix_id}.wav"),
                    's2_path': os.path.join(split_name, 's2', f"{mix_id}.wav"),
                    's1_speaker': spk1,
                    's2_speaker': spk2,
                    'snr_db': f"{snr:.2f}"
                })

                successful += 1
                fail_count = 0
                pbar.update(1)

            except ShortAudioError:
                # 短句不算失败，单独计数，不影响熔断
                skip_short += 1
                continue

            except (SilenceAudioError, sf.LibsndfileError, ValueError, IndexError) as e:
                fail_count += 1
                if fail_count > MAX_FAILS:
                    pbar.close()
                    print(f"\n[警告] 连续 {MAX_FAILS} 次生成失败，"
                          f"疑似系统性问题，提前终止。最后错误: {e}")
                    break
                continue
            else:
                # while-else：正常走完 while 后执行（Python 语法）
                pass

        pbar.close()

    print(f"  成功生成: {successful} 条")
    print(f"  因短句丢弃: {skip_short} 条")


def main():
    parser = argparse.ArgumentParser(
        description='基于AISHELL-1生成中文双说话人单通道分离数据集 (v2)')
    
    parser.add_argument('--aishell_dir', type=str, default='D:\\ygt\\sjj\\data_aishell')
    parser.add_argument('--output_dir', type=str, default='D:\\ygt\\aishell1-2mix')
    parser.add_argument('--duration', type=float, default=4.0,
                        help='每条混合音频的时长（秒）')
    parser.add_argument('--target_dbfs', type=float, default=-25.0,
                        help='归一化目标RMS（dBFS）')
    parser.add_argument('--snr_low', type=float, default=0,
                        help='SNR 范围下限（dB）')
    parser.add_argument('--snr_high', type=float, default=5,
                        help='SNR 范围上限（dB）')
    parser.add_argument('--num_train', type=int, default=20000,
                        help='训练集混合数量')
    parser.add_argument('--num_dev', type=int, default=3000,
                        help='验证集混合数量')
    parser.add_argument('--num_test', type=int, default=3000,
                        help='测试集混合数量')
    parser.add_argument('--seed', type=int, default=42,
                        help='全局随机种子')
    args = parser.parse_args()

    setup_seed(args.seed)

    # 检查路径
    wav_root = os.path.join(args.aishell_dir, 'wav')
    if not os.path.exists(wav_root):
        if os.path.exists(os.path.join(args.aishell_dir, 'train')):
            wav_root = args.aishell_dir
        else:
            raise FileNotFoundError(
                "请指定正确的 AISHELL 根目录"
                "（包含 wav 文件夹或直接包含 train/dev/test）")

    splits = ['train', 'dev', 'test']
    configs = {
        'train': args.num_train,
        'dev': args.num_dev,
        'test': args.num_test
    }

    for split in splits:
        split_path = os.path.join(wav_root, split)
        if os.path.exists(split_path):
            print(f"\nProcessing {split}...")
            speaker_files = collect_speaker_files(split_path)
            split_seed = (args.seed + deterministic_hash(split)) & 0xFFFFFFFF
            generate_mixtures(
                speaker_files, args.output_dir, split,
                args.duration, 8000,
                (args.snr_low, args.snr_high),
                configs[split],
                target_dbfs=args.target_dbfs,
                seed=split_seed
            )
            print(f"  {split} 完成。")


if __name__ == '__main__':
    main()
