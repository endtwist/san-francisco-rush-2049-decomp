"""tools/audio/rec/check.py metrics.txt — table + pass/fail of the 48 kHz validation cases.
Tolerances: envelope r >= 0.95 and median |dB| <= 1.0; spectral cosine
(60 Hz-5 kHz) median >= 0.95; onsets (when the reference has >= 3) >= 90 % found, median
offset <= 5 ms; pitch (isolated cases with >= 10 periodic windows; polyphonic mixes have no
single f0) median <= 10 cents; L/R balance within 1 dB."""
import json, sys
rows = [l.split(' ', 1) for l in open(sys.argv[1]) if l.strip()]
def num(m, k, missing):
    v = m.get(k)
    return missing if v is None else v   # a metric of exactly 0 (identical outputs) is a value, not a missing one
fail = 0
hdr = '%-15s %6s %7s %6s %6s %6s %5s %6s %6s %6s %7s %6s %s' % ('case', 'sec', 'env_r', 'env_dB', 'spec5k', 'spec10', 'ons', 'found', 'on_ms', 'pitchN', 'cents', 'bal', 'verdict')
print('== 48 kHz vs reference =='); print(hdr)
for name, js in rows:
    m = json.loads(js); bad = []
    if num(m, 'envelope_r', 0) < 0.95: bad.append('env_r')
    if num(m, 'envelope_med_abs_db', 9) > 1.0: bad.append('env_dB')
    if num(m, 'spectral_cos_med', 0) < 0.95: bad.append('spec')
    if m.get('onsets_ref', 0) >= 3 and ((99 if m.get('onset_med_ms') is None else m['onset_med_ms']) > 5 or m.get('onset_found', 0) < 0.9): bad.append('onset')
    if not name.startswith('song') and m.get('pitch_windows', 0) >= 10 and m.get('pitch_med_cents', 99) > 10: bad.append('pitch')
    if abs(m.get('balance_diff_db', 0)) > 1.0: bad.append('balance')
    fail += bool(bad)
    f = lambda k, p=3: ('%.*f' % (p, m[k])) if m.get(k) is not None else '-'
    print('%-15s %6.1f %7s %6s %6s %6s %5d %6s %6s %6d %7s %6s %s' % (name, m['seconds'], f('envelope_r'), f('envelope_med_abs_db', 2),
          f('spectral_cos_med'), f('spectral_cos_med_10k'), m.get('onsets_ref', 0), f('onset_found', 2), f('onset_med_ms', 1), m.get('pitch_windows', 0),
          f('pitch_med_cents', 2), f('balance_diff_db', 2), 'PASS' if not bad else 'FAIL ' + ','.join(bad)))
print('%d/%d cases pass' % (len(rows) - fail, len(rows)))
sys.exit(1 if fail else 0)
