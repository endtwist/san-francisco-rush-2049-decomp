#!/usr/bin/env python3
"""tools/audio/native/snr.py OURS.wav REF.wav — N64-rate comparison of two equally aligned WAVs
(the native run's native22.wav against the emulator's recorded RSP output blocks, mixval
MIX_WAV_REF): SNR, correlation, least-squares gain over the common length; and the per-subframe
(192-frame) correlation p10 / median / min over subframes where the reference is not silent.
Same quantities as tools/audio/rec/mixval.c reports for the mixer gate (docs/063 sec. 4)."""
import sys, wave
import numpy as np


def load(p):
    w = wave.open(p)
    x = np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').astype(np.float64)
    return x.reshape(-1, w.getnchannels()), w.getframerate()


a, ra = load(sys.argv[1])
b, rb = load(sys.argv[2])
assert ra == rb, 'rates differ: %d vs %d' % (ra, rb)
n = min(len(a), len(b))
a, b = a[:n].ravel(), b[:n].ravel()
g = float(a @ b / max(b @ b, 1e-9))
err = a - b
snr = 10 * np.log10(max(b @ b, 1e-9) / max(err @ err, 1e-9))
corr = float(a @ b / np.sqrt(max((a @ a) * (b @ b), 1e-9)))
cs = []
for i in range(0, n - 192, 192):
    x, y = a[2 * i:2 * i + 384], b[2 * i:2 * i + 384]
    yy = y @ y
    if yy > 384.0 * 100 * 100:
        cs.append(x @ y / np.sqrt(max((x @ x) * yy, 1e-9)))
cs = np.array(cs) if cs else np.array([0.0])
print('frames %d  SNR %.2f dB  corr %.5f  gain %.4f  subframe corr p10 %.4f median %.4f min %.4f (%d subframes)' % (
    n, snr, corr, g, np.percentile(cs, 10), np.median(cs), cs.min(), len(cs)))
