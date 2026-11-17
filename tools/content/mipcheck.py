#!/usr/bin/env python3
"""Mip-chain checks (references/display-lists-and-textures.md, "Mips"). Used by test_content.py.

A draw with TEXTLOD on and G_TEXTURE level L samples tiles tile..tile+L; the
exporter decodes tiles tile+1..tile+L as the mips of the base tile. What is
checked against independent evidence:
  * dims: every mip tile is the previous level halved (max(1, x // 2), or
    (x + 1) // 2 for an odd extent), shift-scaled, a <= 4-texel tail, or the
    SAME size (the game often repeats level 0 as tile 1 so magnification blends
    a level with itself, references/display-lists-and-textures.md);
  * content: a halved mip is close to a 2x2 box filter of the previous level
    (the ROM mip chains are pre-filtered copies of level 0) and much closer
    than to the box filter of a DIFFERENT texture of the same size (control);
  * Rice: mip tiles Rice dumped are pixel-identical (verdicts from the
    manifests / re-check; none may be 'mismatch').
mip_gate() turns the statistics into failures; a pipeline that drops the mip
chain (e.g. G_TEXTURE level forced to 0) fails it.
"""


def _down(d):
    w, h, a = d['w'], d['h'], d['rgba']
    W, H = max(1, w // 2), max(1, h // 2)
    out = []
    for y in range(H):
        for x in range(W):
            acc = [0, 0, 0]
            for dy in (0, 1):
                for dx in (0, 1):
                    o = 4 * (min(2 * y + dy, h - 1) * w + min(2 * x + dx, w - 1))
                    for c in range(3):
                        acc[c] += a[o + c]
            out.append([v / 4.0 for v in acc])
    return W, H, out


def _mae(d, ref):
    W, H, o = ref
    a = d['rgba']
    return sum(abs(a[4 * i + c] - o[i][c]) for i in range(W * H) for c in range(3)) / (3.0 * W * H)


def _shift_scaled(b, d):
    """tile dims == base tile dims >> (tile shift - base shift) on both axes (shift <= 10 = right shift)."""
    ok = True
    for dim, sh in (('tile_w', 'shifts'), ('tile_h', 'shiftt')):
        k = d.get(sh, 0) - b.get(sh, 0)
        if not (0 < k <= 10 or (k == 0 and d[dim] == b[dim])):
            return False
        ok = ok and d[dim] == max(1, b[dim] >> k)
    return ok


def stats(chains, texs, rice_verdicts=None):
    """chains: {base key: set(tuple(mip keys))}; texs: key -> decoded tile."""
    out = {'chains': len(chains), 'mip_tiles': 0, 'halved': 0, 'same_size': 0, 'bad_dims': [],
           'same_size_same_image': 0, 'mae': [], 'control': [], 'missing': 0}
    pairs = []
    for base, cs in sorted(chains.items()):
        for c in sorted(cs):
            prev = b0 = texs.get(base)
            for mk in c:
                d = texs.get(mk) if mk else None
                if d is None or prev is None:
                    out['missing'] += 1
                    break
                out['mip_tiles'] += 1
                pw, ph, cw, ch = prev['tile_w'], prev['tile_h'], d['tile_w'], d['tile_h']
                # halved: x // 2, or (x + 1) // 2 for an odd tile extent (Track 1 32x21 -> 16x11)
                if cw in (max(1, pw // 2), (pw + 1) // 2) and ch in (max(1, ph // 2), (ph + 1) // 2) and \
                        (cw, ch) != (pw, ph):
                    out['halved'] += 1
                    if (d['w'], d['h']) == (max(1, prev['w'] // 2), max(1, prev['h'] // 2)) and d['w'] * d['h'] >= 4:
                        pairs.append((prev, d))
                elif (cw, ch) == (pw, ph):
                    out['same_size'] += 1
                    out['same_size_same_image'] += d['rgba'] == prev['rgba']
                elif b0 is not None and _shift_scaled(b0, d):
                    # a level skipped: the tile's own shift says how far it is from the base
                    # (Battle 5: 32x48 base, tile 2 = 8x12 with shift 2)
                    out['shift_scaled'] = out.get('shift_scaled', 0) + 1
                elif cw * ch <= 4 and cw <= pw and ch <= ph:
                    # degenerate tail tile (<= 4 texels, e.g. 2x1 after 8x1): authored that way
                    out['degenerate'] = out.get('degenerate', 0) + 1
                else:
                    out['bad_dims'].append([base, mk, [pw, ph], [cw, ch]])
                prev = d
    by_dims = {}
    for p, d in pairs:
        by_dims.setdefault((p['w'], p['h']), []).append(p)
    for p, d in pairs:
        out['mae'].append(_mae(d, _down(p)))
        others = [q for q in by_dims[(p['w'], p['h'])] if q['rgba'] != p['rgba']]
        if others:
            out['control'].append(_mae(d, _down(others[len(out['control']) % len(others)])))
    if rice_verdicts is not None:
        from collections import Counter
        out['rice'] = dict(Counter(rice_verdicts))
    return out


def _median(v):
    v = sorted(v)
    return v[len(v) // 2] if v else None


def summary(s):
    return {k: s.get(k, 0) for k in ('chains', 'mip_tiles', 'halved', 'same_size', 'same_size_same_image',
                                     'shift_scaled', 'degenerate', 'missing')} | {
        'bad_dims': len(s['bad_dims']), 'median_mae': _median(s['mae']), 'median_control': _median(s['control']),
        'pairs': len(s['mae']), 'rice': s.get('rice')}


def mip_gate(s, need_rice_exact=1):
    """-> list of failure strings (empty = pass)."""
    f = []
    if s['chains'] == 0 or s['mip_tiles'] == 0:
        f.append('no mip chains exported (%d chains, %d mip tiles)' % (s['chains'], s['mip_tiles']))
    if s['missing']:
        f.append('%d mip keys without a decoded tile' % s['missing'])
    if s['bad_dims']:
        f.append('%d mip tiles neither halved nor same-size: %s' % (len(s['bad_dims']), s['bad_dims'][:2]))
    med, ctl = _median(s['mae']), _median(s['control'])
    if s['mae'] and med > 8:
        f.append('median |mip - box(previous level)| %.1f > 8' % med)
    if s['mae'] and s['control'] and not ctl >= 2 * med:
        f.append('content control: other-texture median %.1f < 2 x %.1f' % (ctl, med))
    r = s.get('rice')
    if r is not None:
        if r.get('mismatch'):
            f.append('%d mip tiles contradict a Rice dump' % r['mismatch'])
        if r.get('exact', 0) + r.get('crop', 0) < need_rice_exact:
            f.append('fewer than %d mip tiles Rice-identical (%s)' % (need_rice_exact, r))
    return f
