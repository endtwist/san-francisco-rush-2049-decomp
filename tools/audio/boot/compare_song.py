"""tools/audio/boot/compare_song.py OURS.wav REF.wav SECONDS OUTDIR — compare a song as the booted
game plays it (bootaudio --wav, 48 kHz) with the emulator's recording of the same song (mixval
MIX_WAV_REF, 22047 Hz), references/audio-musyx.md

The two runs start the song at different times (the boot reaches the menu on its own schedule),
so both are cut at the song's first sound (10 ms RMS envelope above -40 dBFS after silence),
refined by cross-correlating the 1 ms envelopes over the first 5 s (+-50 ms), and SECONDS of
each are written to OUTDIR/{ours,ref}_cut.wav for tools/audio/rec/metrics.py / check.py (the
references/audio-musyx.md tolerances). Prints the cut points. Needs numpy (python3.13)."""
import sys, wave
import numpy as np


def load(p):
    w = wave.open(p)
    x = np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').astype(np.float64) / 32768.0
    return x.reshape(-1, w.getnchannels()), w.getframerate()


def env(x, sr, hop):
    h = max(1, int(round(sr * hop)))
    n = len(x) // h
    m = x[:n * h].mean(axis=1).reshape(n, h)
    return np.sqrt((m ** 2).mean(axis=1) + 1e-12)


def onset(x, sr):
    e = 20 * np.log10(env(x, sr, 0.01))
    on = np.where(e > -40)[0]
    return on[0] * 0.01 if len(on) else 0.0


def save(p, x, sr):
    w = wave.open(p, 'wb')
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(sr)
    w.writeframes(np.clip(np.round(x * 32768), -32768, 32767).astype('<i2').tobytes())
    w.close()


ours, so = load(sys.argv[1])
ref, sr = load(sys.argv[2])
secs = float(sys.argv[3])
out = sys.argv[4]
t_o, t_r = onset(ours, so), onset(ref, sr)
# refine: 1 ms envelopes, 5 s from 0.1 s before the onsets, best lag within +-50 ms
eo = env(ours[int((t_o - 0.1) * so):], so, 0.001)[:5000]
er = env(ref[int((t_r - 0.1) * sr):], sr, 0.001)[:5000]
best, lag = -2.0, 0
for L in range(-50, 51):
    a = eo[max(0, L):len(eo) + min(0, L)]
    b = er[max(0, -L):len(er) + min(0, -L)]
    n = min(len(a), len(b))
    c = np.corrcoef(a[:n], b[:n])[0, 1]
    if c > best:
        best, lag = c, L
t_o += lag * 0.001
print('cut: ours %.3f s, ref %.3f s (envelope lag %+d ms, r %.3f); %.1f s each' % (t_o, t_r, lag, best, secs))
a = ours[int(t_o * so):int((t_o + secs) * so)]
b = ref[int(t_r * sr):int((t_r + secs) * sr)]
if len(a) < secs * so * 0.99 or len(b) < secs * sr * 0.99:
    print('FAIL: not enough audio (ours %.1f s, ref %.1f s)' % (len(a) / so, len(b) / sr)); sys.exit(1)
save(out + '/ours_cut.wav', a, so)
save(out + '/ref_cut.wav', b, sr)
