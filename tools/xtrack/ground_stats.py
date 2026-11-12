#!/opt/homebrew/bin/python3.13
"""Compare two ground_cmp outputs for the same points (docs/093-n64-road-format.md sec. 4).
    ground_stats.py A.txt B.txt [labelA labelB]"""
import sys
import numpy as np

def load(p):
    a = np.loadtxt(p)
    return dict(hit=a[:, 0] > 0, surf=a[:, 1].astype(int), poly=a[:, 2].astype(int), h=a[:, 3], m=a[:, 4:13])

A, B = load(sys.argv[1]), load(sys.argv[2])
la, lb = (sys.argv[3], sys.argv[4]) if len(sys.argv) > 4 else ('A', 'B')
n = len(A['h'])
both = A['hit'] & B['hit']
print('points %d; ground found: %s %d, %s %d, both %d' % (n, la, A['hit'].sum(), lb, B['hit'].sum(), both.sum()))
dh = np.abs(A['h'] - B['h'])[both]
up_a, up_b = A['m'][both, 3:6], B['m'][both, 3:6]
na = up_a / np.linalg.norm(up_a, axis=1, keepdims=True); nb = up_b / np.linalg.norm(up_b, axis=1, keepdims=True)
ang = np.degrees(np.arccos(np.clip((na * nb).sum(1), -1, 1)))
print('|dh| ft: exact %d (%.1f%%), <1/32 %.1f%%, <0.1 %.1f%%, <0.5 %.1f%%, <2 %.1f%%; median %.4f p90 %.4f p99 %.3f max %.2f' % (
    (dh == 0).sum(), 100 * (dh == 0).mean(), 100 * (dh < 1 / 32).mean(), 100 * (dh < .1).mean(), 100 * (dh < .5).mean(),
    100 * (dh < 2).mean(), np.median(dh), np.percentile(dh, 90), np.percentile(dh, 99), dh.max()))
print('ground normal angle deg: <0.1 %.1f%%, <1 %.1f%%, <5 %.1f%%; median %.3f p90 %.3f p99 %.2f' % (
    100 * (ang < .1).mean(), 100 * (ang < 1).mean(), 100 * (ang < 5).mean(), np.median(ang), np.percentile(ang, 90), np.percentile(ang, 99)))
print('surface type equal %.1f%%' % (100 * (A['surf'][both] == B['surf'][both]).mean()))
