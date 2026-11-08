"""tools/audio/rec/metrics.py OURS.wav REF.wav [--json] — perceptual-level comparison of
the high-level mixer's output (any rate, e.g. 48 kHz) against the emulator reference
(22047 Hz). Needs numpy (python3.13 here). Both files must cover the same tasks
(mixval MIX_WAV_HI / hleref or MIX_WAV_REF). Metrics, all on the mono mix:

  envelope  10 ms RMS envelopes in dB: Pearson r over frames where the reference is
            above -60 dBFS, and median |dB difference|
  onsets    spectral-flux onsets (5 ms hop) found on the reference; each must have an
            output flux peak within +-50 ms: fraction found, median / p95 |offset| ms
  pitch     per 186 ms window, strongest spectral partial (60 Hz-5 kHz, zero-padded,
            interpolated) where both agree within 100 cents: median / p90 |difference|
            and mean signed difference in cents
  spectrum  log-magnitude spectra (93 ms windows, 48 log bands): median cosine similarity
            of mean-removed band levels, 60 Hz-5 kHz (gated) and 60 Hz-10 kHz (reported)
  balance   L/R energy ratio difference in dB
"""
import json, sys, wave
import numpy as np


def load(p):
    w = wave.open(p)
    x = np.frombuffer(w.readframes(w.getnframes()), dtype='<i2').astype(np.float64) / 32768.0
    return x.reshape(-1, w.getnchannels()), w.getframerate()


def frames_rms(x, sr, hop_s=0.010):
    hop = sr * hop_s
    n = int(len(x) / hop)
    idx = (np.arange(n) * hop).astype(int)
    w = int(hop)
    return np.array([np.sqrt(np.mean(x[i:i + w] ** 2) + 1e-12) for i in idx])


def bands_spec(x, sr, win_s, hop_s, nb=64, lo=60.0, hi=10000.0):
    n = int(round(win_s * sr))
    hop = hop_s * sr
    edges = np.geomspace(lo, hi, nb + 1)
    freqs = np.fft.rfftfreq(n, 1.0 / sr)
    bidx = np.digitize(freqs, edges) - 1
    win = np.hanning(n)
    out = []
    for k in range(int((len(x) - n) / hop) + 1):
        i = int(k * hop)
        mag = np.abs(np.fft.rfft(x[i:i + n] * win)) ** 2
        b = np.array([mag[bidx == j].sum() for j in range(nb)]) / n
        out.append(b)
    return np.array(out)


def flux_curve(x, sr):
    s = bands_spec(x, sr, 0.023, 0.005, nb=32, lo=100, hi=5000)
    ls = np.log10(s + 1e-10)
    return np.concatenate([[0], np.maximum(ls[1:] - ls[:-1], 0).sum(1)])   # 5 ms hop


def onsets(flux):
    if len(flux) < 5:
        return np.array([], dtype=int)
    thr = np.median(flux) + 3 * np.std(flux)
    return np.array([i for i in range(1, len(flux) - 1) if flux[i] > thr and flux[i] >= flux[i - 1] and flux[i] > flux[i + 1]], dtype=int)


def f0(x, sr, fmin=60, fmax=2000):
    x = x - x.mean()
    n = len(x)
    if np.sqrt(np.mean(x ** 2)) < 1e-3:
        return None, 0
    spec = np.fft.rfft(x, 2 * n)
    ac = np.fft.irfft(spec * np.conj(spec))[:n]
    ac /= ac[0] + 1e-12
    lo, hi = int(sr / fmax), min(int(sr / fmin), n - 2)
    if hi <= lo:
        return None, 0
    seg = ac[lo:hi]
    # first strong peak (avoid octave errors): earliest local max above 0.9 * global max
    gmax = seg.max()
    for i in range(1, len(seg) - 1):
        if seg[i] >= 0.9 * gmax and seg[i] >= seg[i - 1] and seg[i] >= seg[i + 1]:
            k = i + lo
            a, b, c = ac[k - 1], ac[k], ac[k + 1]
            d = 0.5 * (a - c) / (a - 2 * b + c + 1e-12)
            return sr / (k + d), b
    return None, 0


def compare(ours_p, ref_p):
    o, so = load(ours_p)
    r, sr = load(ref_p)
    om, rm = o.mean(1), r.mean(1)
    dur = min(len(om) / so, len(rm) / sr)
    om, rm = om[:int(dur * so)], rm[:int(dur * sr)]
    res = dict(seconds=round(dur, 2), ours_rate=so, ref_rate=sr)
    # envelope
    eo, er = 20 * np.log10(frames_rms(om, so)), 20 * np.log10(frames_rms(rm, sr))
    n = min(len(eo), len(er)); eo, er = eo[:n], er[:n]
    m = er > -60
    res['envelope_r'] = float(np.corrcoef(eo[m], er[m])[0, 1]) if m.sum() > 10 else None
    res['envelope_med_abs_db'] = float(np.median(np.abs(eo[m] - er[m]))) if m.sum() else None
    # onsets: detected on the reference; for each, the nearest output flux peak within
    # +-50 ms that exceeds the output's own median + 1 sd; offset = its distance
    fo, fr = flux_curve(om, so), flux_curve(rm, sr)
    n = min(len(fo), len(fr)); fo, fr = fo[:n], fr[:n]
    orf = onsets(fr)
    if len(orf):
        lvl = np.median(fo) + np.std(fo)
        d = []
        for i in orf:
            a, b = max(1, i - 10), min(n - 1, i + 11)
            cand = [j for j in range(a, b) if fo[j] > lvl and fo[j] >= fo[j - 1] and fo[j] >= fo[j + 1]]
            d.append(min(abs(j - i) for j in cand) * 5.0 if cand else 1e9)
        d = np.array(d); ok = d < 1e9
        res.update(onsets_ref=int(len(orf)), onset_found=float(ok.mean()),
                   onset_med_ms=float(np.median(d[ok])) if ok.any() else None,
                   onset_p95_ms=float(np.percentile(d[ok], 95)) if ok.any() else None,
                   onset_within_20ms=float(np.mean(d <= 20)))
    else:
        res.update(onsets_ref=0)
    # pitch: strongest spectral peak (60 Hz-5 kHz) per 186 ms window, 8x zero padding +
    # parabolic interpolation; windows where both peaks are the same partial (< 100 cents
    # apart, peak > 20 dB above the window median) give the cents difference
    cents = []
    W, W2 = 0.093, 0.186
    def peak(x, rate):
        n = len(x)
        if np.sqrt(np.mean(x ** 2)) < 1e-3:
            return None
        sp = np.abs(np.fft.rfft((x - x.mean()) * np.hanning(n), 8 * n))
        fr = np.fft.rfftfreq(8 * n, 1.0 / rate)
        m = (fr >= 60) & (fr <= 5000)
        idx = np.flatnonzero(m)
        k = idx[np.argmax(sp[idx])]
        if 20 * np.log10(sp[k] / (np.median(sp[idx]) + 1e-12)) < 20:
            return None
        a, b, c = np.log(sp[k - 1] + 1e-12), np.log(sp[k] + 1e-12), np.log(sp[k + 1] + 1e-12)
        d = 0.5 * (a - c) / (a - 2 * b + c + 1e-12)
        return (k + d) * rate / (8 * n)
    for k in range(int(dur / W2) - 1):
        a = peak(om[int(k * W2 * so):int((k + 1) * W2 * so)], so)
        b = peak(rm[int(k * W2 * sr):int((k + 1) * W2 * sr)], sr)
        if a and b and abs(1200 * np.log2(a / b)) < 100:
            cents.append(1200 * np.log2(a / b))
    if cents:
        c = np.abs(np.array(cents))
        res.update(pitch_windows=len(cents), pitch_med_cents=float(np.median(c)), pitch_p90_cents=float(np.percentile(c, 90)),
                   pitch_mean_signed_cents=float(np.mean(cents)))
    # spectrum: 60 Hz - 5 kHz (pass/fail band: below the RSP 4-tap kernel's roll-off and
    # imaging region, where a flat band-limited resampler is expected to differ) and
    # 60 Hz - 10 kHz (reported)
    for tag, hi in (('', 5000.0), ('_10k', 10000.0)):
        so_b, sr_b = bands_spec(om, so, W, W, nb=48, hi=hi), bands_spec(rm, sr, W, W, nb=48, hi=hi)
        n = min(len(so_b), len(sr_b))
        sims = []
        for i in range(n):
            if sr_b[i].sum() < 1e-7:
                continue
            a, b = np.log10(so_b[i] + 1e-10), np.log10(sr_b[i] + 1e-10)
            a, b = a - a.mean(), b - b.mean()
            sims.append(float(a @ b / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-12)))
        if sims:
            res['spectral_windows' + tag] = len(sims)
            res['spectral_cos_med' + tag] = float(np.median(sims))
            res['spectral_cos_p10' + tag] = float(np.percentile(sims, 10))
    # balance
    def bal(x):
        return 10 * np.log10((np.mean(x[:, 0] ** 2) + 1e-12) / (np.mean(x[:, 1] ** 2) + 1e-12))
    res['balance_diff_db'] = float(bal(o[:int(dur * so)]) - bal(r[:int(dur * sr)]))
    return res


if __name__ == '__main__':
    r = compare(sys.argv[1], sys.argv[2])
    if '--json' in sys.argv:
        print(json.dumps(r))
    else:
        for k, v in r.items():
            print('%-22s %s' % (k, round(v, 4) if isinstance(v, float) else v))
