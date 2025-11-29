#!/usr/bin/env python
"""
demo_features.py

產生一段測試語音訊號，並使用 speechfeat (C backend) 計算：

- waveform
- short-time RMS
- short-time pitch
- FBANK spectrogram
- MFCC features

再用 matplotlib 畫成圖，給學生 / 研究人員做教學示範。
"""

import numpy as np
import matplotlib.pyplot as plt

import speechfeat  # 本模組即為我們的 C extension wrapper


def frame_signal(x, frame_len, frame_shift):
    """簡單的 framing，回傳 2D ndarray (num_frames, frame_len)."""
    num_samples = len(x)
    frames = []
    for start in range(0, num_samples - frame_len + 1, frame_shift):
        frames.append(x[start:start + frame_len])
    return np.stack(frames, axis=0)


def main():
    sr = 16000
    duration = 2.0  # seconds
    t = np.linspace(0, duration, int(sr * duration), endpoint=False)

    # 測試訊號：逐漸變化的 F0 + 一點噪音
    f0_start, f0_end = 120.0, 240.0
    inst_f0 = np.linspace(f0_start, f0_end, len(t))
    phase = 2 * np.pi * np.cumsum(inst_f0) / sr
    x = 0.6 * np.sin(phase) + 0.05 * np.random.randn(len(t))

    # framing 設定
    frame_len_ms = 32
    frame_shift_ms = 10
    frame_len = int(sr * frame_len_ms / 1000)
    frame_shift = int(sr * frame_shift_ms / 1000)

    frames = frame_signal(x, frame_len, frame_shift)
    num_frames = frames.shape[0]
    times = np.arange(num_frames) * frame_shift / sr

    # 短時 RMS / pitch / FBANK / MFCC
    rms_vals = []
    pitch_vals = []
    fbank_list = []
    mfcc_list = []

    fft_size = 512
    num_mel = 40
    num_mfcc = 13
    fmin = 20.0
    fmax = sr / 2.0

    for i in range(num_frames):
        frame = frames[i].astype(np.float32)

        # RMS
        rms_vals.append(speechfeat.rms(frame.tolist()))

        # pitch
        f0 = speechfeat.pitch(frame.tolist(), sr, 60.0, 400.0)
        pitch_vals.append(f0)

        # FBANK
        fb = speechfeat.fbank(frame.tolist(), sr, fft_size, num_mel, fmin, fmax)
        fbank_list.append(fb)

        # MFCC
        mf = speechfeat.mfcc(frame.tolist(), sr, fft_size, num_mel, num_mfcc, fmin, fmax)
        mfcc_list.append(mf)

    rms_vals = np.asarray(rms_vals)
    pitch_vals = np.asarray(pitch_vals)
    fbank_mat = np.asarray(fbank_list).T  # shape: (num_mel, num_frames)
    mfcc_mat = np.asarray(mfcc_list).T    # shape: (num_mfcc, num_frames)

    # dB 轉換（只是視覺化）
    fbank_db = 20 * np.log10(np.maximum(fbank_mat, 1e-6))

    # ===== 畫圖 =====
    fig, axs = plt.subplots(4, 1, figsize=(10, 12), sharex=True)

    # 1. waveform
    axs[0].plot(np.arange(len(x)) / sr, x)
    axs[0].set_title("Waveform")
    axs[0].set_ylabel("Amplitude")

    # 2. RMS + pitch
    ax1 = axs[1]
    ax1.plot(times, rms_vals, label="RMS")
    ax1.set_ylabel("RMS")
    ax1.set_title("Short-time RMS & Pitch")

    ax2 = ax1.twinx()
    ax2.plot(times, pitch_vals, "r-", label="Pitch (Hz)")
    ax2.set_ylabel("Pitch (Hz)")

    # 合併 legend
    lines_1, labels_1 = ax1.get_legend_handles_labels()
    lines_2, labels_2 = ax2.get_legend_handles_labels()
    ax1.legend(lines_1 + lines_2, labels_1 + labels_2, loc="upper right")

    # 3. FBANK spectrogram
    im1 = axs[2].imshow(
        fbank_db,
        origin="lower",
        aspect="auto",
        interpolation="nearest",
        extent=[times[0], times[-1], 0, num_mel],
    )
    axs[2].set_ylabel("Mel bin")
    axs[2].set_title("FBANK log-energies (dB)")
    fig.colorbar(im1, ax=axs[2], orientation="vertical", label="dB")

    # 4. MFCC
    im2 = axs[3].imshow(
        mfcc_mat,
        origin="lower",
        aspect="auto",
        interpolation="nearest",
        extent=[times[0], times[-1], 0, num_mfcc],
    )
    axs[3].set_ylabel("MFCC idx")
    axs[3].set_xlabel("Time (s)")
    axs[3].set_title("MFCC")
    fig.colorbar(im2, ax=axs[3], orientation="vertical", label="coeff")

    plt.tight_layout()
    plt.show()


if __name__ == "__main__":
    main()
