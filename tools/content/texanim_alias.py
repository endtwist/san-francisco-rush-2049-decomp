#!/usr/bin/env python3
"""Animated textures of a venue -> stable keys for the renderer.

The game animates textures by rewriting texture display lists every frame
(tex_anim_update 0x800BD2C8, game/objects/texanim.c, references/tracks-and-roads.md):

  table 0x8011A840[track]  0x14-byte entries {name*, s16 cur, s16 period,
      s8 step, u8 type, s16 rate, f32 timer, ptr}: types 9/10 = UV scroll
      (tex_dl_scroll rewrites the ULS / ULT field of every G_SETTILESIZE of
      the texture DL `ptr`, offset halved per smaller mip tile; cur += step *
      ticks (ticks = 2), wrapped by period; offset = cur >> 2), types 0-8 =
      TLUT colour animation of the palette at `ptr`.
  table 0x8011A31C[track]  {s16 nframes, s16 txhd, s16 dir, s16 cur, f32 timer,
      f32 period, frames*}; frame = {name*, TXHD*, image}: flipbook, the first
      G_SETTIMG of the texture DL at TXHD+0x18 gets the frame's image (or the
      TXHD DL pointer itself is swapped when TXHD+0x1C bit 27 is set).

Every animation frame is a different TMEM image, so a different references/display-lists-and-textures.md key.
This module replays each animation over ALL its states on a patched copy of
the dump (the same DL rewrites the game does, ported from texanim.c), re-walks
every venue/prop stream that calls the animated texture DL from the same
state the export used, and records the key each triangle gets in each state.

Output (<name>_aliases.json):
  aliases: {frame key: canonical key}   canonical = the key in state 0 (frame 0
           of a flipbook, offset 0 of a scroll, the palette as loaded for TLUT
           animations) -- a pack overrides packs/<canonical>.png for all frames.
  groups:  {group id: {kind, name, dl, keys (state order), export_key,
           states, step/period/rate/ticks or frame period, uv origin ...}}
"""
import struct
import dlwalk

TICKS = 2                      # u32 0x8002EB98 at call time
TIMER_UNIT = 1.0 / 30          # rate * 0x80123E28 (0.0333333) seconds


class PatchRAM:
    """Writable copy of an RDRAM (same accessors)."""
    def __init__(self, ram):
        self.d = bytearray(ram.d)
        self.path = ram.path

    def rd(self, a, n):
        o = a - 0x80000000
        return bytes(self.d[o:o + n])

    def u8(self, a): return self.d[a - 0x80000000]
    def u16(self, a): return struct.unpack_from('>H', self.d, a - 0x80000000)[0]
    def s16(self, a): return struct.unpack_from('>h', self.d, a - 0x80000000)[0]
    def u32(self, a): return struct.unpack_from('>I', self.d, a - 0x80000000)[0]
    def f32(self, a): return struct.unpack_from('>f', self.d, a - 0x80000000)[0]
    def w32(self, a, v): struct.pack_into('>I', self.d, a - 0x80000000, v & 0xFFFFFFFF)


def _dl_skip(op):
    c = op & 0xC0
    return c in (0x40, 0x80) or 9 <= op < 0x40 or 0xC0 <= op < 0xD6


def tex_dl_set_image(ram, dl, img):
    """texanim.c tex_dl_set_image (0x800BD080)."""
    a = dl
    while True:
        op = ram.u32(a) >> 24
        if not _dl_skip(op):
            if op == 0xFD:
                ram.w32(a + 4, img)
                return
            if op == 0xDF:
                return
        a += 8


def tex_dl_scroll(ram, dl, s, t):
    """texanim.c tex_dl_scroll (0x800BD104) with lrs = lrt = -1."""
    vs = vt = -1
    a = dl
    while True:
        w0 = ram.u32(a)
        op = w0 >> 24
        if _dl_skip(op):
            a += 8
            continue
        if op != 0xF2:
            if op == 0xDF:
                return
            a += 8
            continue
        if s >= 0:
            sz = ((ram.u32(a + 4) & 0x00FFF000) >> 12) + 4
            if vs < 0:
                vs = sz
            else:
                while sz < vs:
                    vs >>= 1
                    s >>= 1
            ram.w32(a, (w0 & 0xFF000FFF) | (s << 12))
        if t >= 0:
            sz = (ram.u32(a + 4) & 0xFFF) + 4
            w0 = ram.u32(a)
            if vt < 0:
                vt = sz
            else:
                while sz < vt:
                    vt >>= 1
                    t >>= 1
            ram.w32(a, (w0 & 0xFFFFF000) | t)
        a += 8


def _s8(v):
    return v - 256 if v > 127 else v


def read_tables(ram):
    trk = _s8(ram.u8(0x8014978C))
    scroll, flip = [], []
    e = ram.u32(0x8011A840 + trk * 4)
    if e and ram.u32(e):
        while True:
            scroll.append({'at': e, 'name': ram.cstr(ram.u32(e), 16) if ram.u32(e) else None,
                           'cur': ram.s16(e + 4), 'period': ram.s16(e + 6), 'step': _s8(ram.u8(e + 8)),
                           'type': ram.u8(e + 9), 'rate': ram.s16(e + 10), 'ptr': ram.u32(e + 16)})
            if ram.u32(e + 0x14) == 0:
                break
            e += 0x14
    f = ram.u32(0x8011A31C + trk * 4)
    if f and ram.s16(f):
        while True:
            n, fr = ram.s16(f), ram.u32(f + 0x10)
            frames = [{'name': ram.cstr(ram.u32(fr + 12 * i), 16), 'txhd': ram.u32(fr + 12 * i + 4),
                       'image': ram.u32(fr + 12 * i + 8)} for i in range(n)]
            txhd = frames[ram.s16(f + 2)]['txhd']
            flip.append({'at': f, 'n': n, 'txhd_index': ram.s16(f + 2), 'dir': ram.s16(f + 4), 'cur': ram.s16(f + 6),
                         'period_s': round(ram.f32(f + 0xC), 6), 'frames_at': fr, 'frames': frames, 'txhd': txhd,
                         'dl': ram.u32(txhd + 0x18), 'swap': bool(ram.u32(txhd + 0x1C) & 0x08000000),
                         'gated_fire': fr == 0x8011905C})
            if ram.s16(f + 0x14) == 0:
                break
            f += 0x14
    return trk, scroll, flip


def calls_of(ram, cmds, limit=200000):
    """Set of G_DL (push) targets called from a stream, nested calls included."""
    out, stack, a, seen = set(), [], cmds, 0
    while seen < limit:
        seen += 1
        w0, w1 = ram.u32(a), ram.u32(a + 4)
        op = w0 >> 24
        if op == 0xDE:
            tgt = w1 | 0x80000000
            if (w0 >> 16) & 0xFF == 0:
                out.add(tgt)
                if len(stack) < 16 and tgt not in out - {tgt}:
                    stack.append(a + 8)
                    a = tgt
                    continue
            else:
                a = tgt
                continue
        elif op == 0xDF:
            if not stack:
                return out
            a = stack.pop()
            continue
        a += 8
    return out


def _walk_keys(ram, cmds, state, fresh_tmem):
    import track_mesh
    st = track_mesh.fresh(state) if fresh_tmem else state.copy()
    w = track_mesh.StreamWalker(ram, st)
    w.on_branch = lambda a, tgt: None
    tris = []
    try:
        w.run(cmds, tris.append)
    except dlwalk.UnknownCommand:
        return None, w
    return [(t.tex, t.tile, t.prog) for t in tris], w


def build(ram, streams, max_states=256):
    """streams: [(object name, cmds, state, fresh_tmem)] exactly as the export
    walked them. -> (aliases, groups, textures of every animation state, report)."""
    trk, scroll, flip = read_tables(ram)
    calls = {}
    for nm, cmds, st, fr in streams:
        calls[cmds] = calls_of(ram, cmds)
    groups, aliases, textures, rep = {}, {}, {}, {'track_index': trk, 'scroll_entries': len(scroll),
                                                   'flipbook_entries': len(flip), 'unused': []}

    def users(dl):
        return [(nm, c, st, fr) for nm, c, st, fr in streams if dl in calls[c]]

    def states_keys(dl, patchers):
        """per state: {(object, tri index): key} for triangles drawn after a call of dl."""
        us = users(dl)
        out = []
        for patch in patchers:
            pr = PatchRAM(ram)
            patch(pr)
            m = {}
            for nm, c, st, fr in us:
                ks, w = _walk_keys(pr, c, st, fr)
                if ks is None:
                    continue
                for i, (k, tile, prog) in enumerate(ks):
                    if prog == '%08X' % dl and k not in (None, dlwalk.SHADE):
                        m[(nm, i)] = (k, tile)
                textures.update({k: w.textures[k] for k, _, _ in ks if k in w.textures})
            out.append(m)
        return us, out

    def group(gid, info, per_state, export_state):
        """one group per (tri slot -> key sequence) pattern."""
        seqs = {}
        for slot in per_state[0]:
            seq = tuple(s.get(slot, (None, None))[0] for s in per_state)
            seqs.setdefault(seq, []).append(slot)
        for j, (seq, slots) in enumerate(sorted(seqs.items(), key=lambda kv: str(kv[0]))):
            tile = per_state[0][slots[0]][1]
            g = dict(info)
            g.update(keys=list(seq), canonical=seq[0], export_key=seq[export_state], tile=tile,
                     distinct_keys=len(set(seq)), triangles=len(slots),
                     objects=sorted({s[0] for s in slots}))
            gname = '%s/tile%d' % (gid, tile) if len(seqs) == 1 else '%s/%d' % (gid, j)
            groups[gname] = g
            for k in seq:
                if k and k != seq[0]:
                    if aliases.get(k, seq[0]) != seq[0]:
                        rep.setdefault('conflicts', []).append(k)
                    aliases[k] = seq[0]

    for e in scroll:
        dl = e['ptr']
        if e['type'] not in (9, 10):
            rep['unused'].append({'name': e['name'], 'type': e['type'], 'reason': 'TLUT animation type %d: '
                                  'palette states not enumerated (none in the captured venues)' % e['type']})
            continue
        axis = 's' if e['type'] == 9 else 't'
        stepq = e['step'] * TICKS
        curs = []
        c = 0
        for _ in range(4096):
            if c in curs:
                break
            curs.append(c)
            c = (c + stepq) % e['period'] if stepq else c
        offs = sorted({c >> 2 for c in curs})
        if len(offs) > max_states:
            offs = offs[::-(-len(offs) // max_states)]
        cur_off = e['cur'] >> 2
        offs = sorted(set(offs) | {cur_off})     # the export state is one of the enumerated states

        def mk(o):
            return lambda pr: tex_dl_scroll(pr, dl, o if axis == 's' else -1, o if axis == 't' else -1)
        us, per = states_keys(dl, [mk(o) for o in offs])
        if not us:
            rep['unused'].append({'name': e['name'], 'dl': '%08X' % dl, 'reason': 'no exported stream calls this DL'})
            continue
        info = {'kind': 'uv_scroll', 'name': e['name'], 'dl': '%08X' % dl, 'axis': axis, 'step': e['step'],
                'ticks_per_update': TICKS, 'rate': e['rate'], 'update_period_s': round(e['rate'] * TIMER_UNIT, 6),
                'period': e['period'], 'cur_at_export': e['cur'], 'offset_at_export': cur_off,
                'offsets': offs, 'speed_texels_per_s': round(e['step'] * TICKS / (e['rate'] * TIMER_UNIT) / 16.0, 4),
                'uv_note': 'tile offset = cur >> 2 in 10.2 texels (base tile; halved per smaller mip tile). '
                           'Exported UVs are tile-relative at offset_at_export: uv(offset) = uv_export + '
                           '(offset_at_export - offset) * 8 on the scrolled axis (10.5 units)'}
        group('%s@%08X' % (e['name'], dl), info, per, offs.index(cur_off))
    for e in flip:
        dl = e['dl']
        if e['swap']:
            rep['unused'].append({'txhd': '%08X' % e['txhd'], 'reason': 'TXHD pointer-swap flipbook: the frame '
                                  'image replaces the DL pointer at TXHD+0x18; no exported stream calls through it'})
            continue

        def mk(img):
            return lambda pr: tex_dl_set_image(pr, dl, img)
        us, per = states_keys(dl, [mk(fr['image']) for fr in e['frames']])
        if not us:
            rep['unused'].append({'name': e['frames'][0]['name'], 'dl': '%08X' % dl,
                                  'reason': 'no exported stream calls this DL (shared FX)'})
            continue
        info = {'kind': 'flipbook', 'name': e['frames'][e['txhd_index']]['name'], 'dl': '%08X' % dl,
                'frames': [f['name'] for f in e['frames']], 'images': ['%08X' % f['image'] for f in e['frames']],
                'frame_period_s': e['period_s'], 'direction': 'forward' if e['dir'] else 'reverse',
                'frame_at_export': e['cur'],
                'note': 'fire flipbooks (frames 0x8011905C) are skipped by the game on tracks 0-5 when '
                        '0x80156994 == 0' if e['gated_fire'] else None}
        cur = PatchRAM(ram)
        exp_img = None
        a = dl
        while True:
            op = cur.u32(a) >> 24
            if op == 0xFD:
                exp_img = cur.u32(a + 4)
                break
            if op == 0xDF:
                break
            a += 8
        ex = [i for i, f in enumerate(e['frames']) if f['image'] == exp_img]
        group('%s@%08X' % (info['name'], dl), info, per, ex[0] if ex else 0)
    return aliases, groups, textures, rep
