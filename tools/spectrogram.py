"""spectrogram.py: a picture of a WAV render (the PC is silent, so renders are judged by eye and by numbers).

  python -I -B tools/spectrogram.py in.wav out.png [--from S] [--to S] [--px-per-s 60] [--height 300]

Time runs left to right (a faint line each second, a brighter one each ten), frequency bottom to top on a log scale
from 40 Hz to 16 kHz (faint lines at 100 Hz, 1 kHz and 10 kHz), loudness from dark (-90 dB) to bright (0 dB). Below
it, the short-term level (400 ms windows) as a line from -60 to 0 dBFS.
"""
import sys
import wave

import numpy as np
from PIL import Image, ImageDraw


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    src, dst = argv[1], argv[2]
    opts = dict(zip(argv[3::2], argv[4::2]))
    t0, t1 = float(opts.get("--from", 0)), float(opts.get("--to", 1e9))
    pps, height = float(opts.get("--px-per-s", 60)), int(opts.get("--height", 300))
    with wave.open(src, "rb") as w:
        n, ch, rate = w.getnframes(), w.getnchannels(), w.getframerate()
        x = np.frombuffer(w.readframes(n), dtype="<i2").astype(np.float64).reshape(-1, ch) / 32768.0
    x = x.mean(axis=1)
    x = x[int(t0 * rate): int(min(t1, len(x) / rate) * rate)]
    hop = int(rate / pps)
    win = 4096
    w = np.hanning(win)
    frames = max(1, (len(x) - win) // hop)
    lo, hi = np.log(40.0), np.log(16000.0)
    freqs = np.fft.rfftfreq(win, 1.0 / rate)
    rows = np.exp(lo + (hi - lo) * (np.arange(height)[::-1] + 0.5) / height)
    idx = np.clip(np.searchsorted(freqs, rows), 1, len(freqs) - 1)
    img = np.zeros((height, frames))
    for f in range(frames):
        seg = x[f * hop: f * hop + win]
        if len(seg) < win:
            break
        mag = np.abs(np.fft.rfft(seg * w)) / (win / 4)
        img[:, f] = 20 * np.log10(mag[idx] + 1e-9)
    v = np.clip((img + 90) / 90, 0, 1)
    # a dark-to-bright palette: black, violet, orange, white
    stops = np.array([[0, 0, 0], [60, 10, 110], [220, 90, 40], [255, 240, 200]], dtype=float)
    pos = v * (len(stops) - 1)
    i0 = np.clip(pos.astype(int), 0, len(stops) - 2)
    frac = (pos - i0)[..., None]
    rgb = stops[i0] * (1 - frac) + stops[i0 + 1] * frac
    level_h = 80
    out = Image.new("RGB", (frames, height + level_h + 4), (16, 16, 20))
    out.paste(Image.fromarray(rgb.astype(np.uint8)), (0, 0))
    d = ImageDraw.Draw(out)
    for hz in (100, 1000, 10000):
        y = height - (np.log(hz) - lo) / (hi - lo) * height
        d.line([(0, y), (frames, y)], fill=(70, 70, 90))
    for s in range(int(len(x) / rate) + 1):
        xx = s * pps
        d.line([(xx, 0), (xx, height)], fill=(120, 120, 140) if s % 10 == 0 else (45, 45, 55))
    # short-term level
    blk = int(0.4 * rate)
    pts = []
    for f in range(frames):
        c = f * hop
        seg = x[max(0, c - blk // 2): c + blk // 2]
        db = 10 * np.log10(np.mean(seg ** 2) + 1e-12) if len(seg) else -90
        y = height + 4 + (1 - np.clip((db + 60) / 60, 0, 1)) * (level_h - 1)
        pts.append((f, y))
    d.line(pts, fill=(120, 220, 160))
    for dbm in (-12, -24, -36, -48):
        y = height + 4 + (1 - (dbm + 60) / 60) * (level_h - 1)
        d.line([(0, y), (frames, y)], fill=(40, 60, 50))
    out.save(dst)
    print("spectrogram: %s (%d x %d, %.1f s)" % (dst, out.width, out.height, len(x) / rate))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
