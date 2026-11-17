#!/usr/bin/env python3
"""Texture programs (the DL a G_DL/DE bind points at) -> RGBA8888.

Every Rush 2049 object texture program is self-contained (T1 survey, 278/278):
    FD SETTIMG(src) F5 SETTILE(7) E6 F3 LOADBLOCK(lrs,dxt) E7
    [D7 G_TEXTURE] F5/F2 render tile 0 (+ mip tiles 1..n)
    [FD SETTIMG(tlut) E8 F5 E6 F0 LOADTLUT(count) E7] E3 SETOTHERMODE_H(TEXTLUT) DF
The decoder takes EVERYTHING from those commands (GBI semantics):
  fmt/size/line/tmem/palette/cms/cmt  <- render tile 0 F5
  w,h                                 <- tile 0 F2 (10.2 fixed)
  TLUT address/count                  <- trailing FD + F0
  TLUT type (RGBA16 / IA16)           <- E3 G_MDSFT_TEXTLUT value
  row stride                          <- line*8 bytes (TMEM words per row)
  odd-row dword swap                  <- LOADBLOCK dxt == 0 (no hardware
     interleave on load, so the cart data is stored pre-interleaved; this is
     the doc-029 "dxt==0 family"); dxt > 0 rows are plain.
This replaces the v2f heuristics of references/display-lists-and-textures.md (nibble/byte histograms to guess
CI4 vs CI8, palette-less textures skipped) -- validated against Rice dumps by
rice_compare.py.
"""
import struct

FMT = {0: 'RGBA', 1: 'YUV', 2: 'CI', 3: 'IA', 4: 'I'}
SIZE_BITS = {0: 4, 1: 8, 2: 16, 3: 32}


class TexError(Exception):
    pass


def parse_program(ram, addr, max_cmds=96):
    p = {'addr': addr, 'tiles': {}, 'tlut': None, 'tt': None, 'load': None, 'settimg': []}
    a = addr
    for _ in range(max_cmds):
        w0, w1 = ram.u32(a), ram.u32(a + 4)
        op = w0 >> 24
        if op == 0xFD:
            p['settimg'].append({'fmt': (w0 >> 21) & 7, 'size': (w0 >> 19) & 3,
                                 'width': (w0 & 0xFFF) + 1, 'addr': w1 | 0x80000000, 'at': a})
        elif op == 0xF5:
            t = (w1 >> 24) & 7
            d = p['tiles'].setdefault(t, {})
            d.update({'fmt': (w0 >> 21) & 7, 'size': (w0 >> 19) & 3, 'line': (w0 >> 9) & 0x1FF,
                      'tmem': w0 & 0x1FF, 'pal': (w1 >> 20) & 0xF, 'cmt': (w1 >> 18) & 3,
                      'maskt': (w1 >> 14) & 0xF, 'shiftt': (w1 >> 10) & 0xF, 'cms': (w1 >> 8) & 3,
                      'masks': (w1 >> 4) & 0xF, 'shifts': w1 & 0xF})
        elif op == 0xF2:
            t = (w1 >> 24) & 7
            d = p['tiles'].setdefault(t, {})
            uls, ult = (w0 >> 12) & 0xFFF, w0 & 0xFFF
            lrs, lrt = (w1 >> 12) & 0xFFF, w1 & 0xFFF
            d.update({'w': (lrs - uls) // 4 + 1, 'h': (lrt - ult) // 4 + 1, 'uls': uls, 'ult': ult})
        elif op == 0xF3:
            p['load'] = {'kind': 'block', 'tile': (w1 >> 24) & 7, 'lrs': (w1 >> 12) & 0xFFF,
                         'dxt': w1 & 0xFFF, 'img': p['settimg'][-1] if p['settimg'] else None}
        elif op == 0xF4:
            p['load'] = {'kind': 'tile', 'tile': (w1 >> 24) & 7, 'w0': w0, 'w1': w1,
                         'img': p['settimg'][-1] if p['settimg'] else None}
        elif op == 0xF0:
            cnt = ((w1 >> 14) & 0x3FF) + 1
            p['tlut'] = {'addr': p['settimg'][-1]['addr'], 'count': cnt,
                         'tmem': p['tiles'].get((w1 >> 24) & 7, {}).get('tmem')}
            p.setdefault('tluts', []).append(p['tlut'])
        elif op == 0xE3:
            sft = 32 - ((w0 >> 8) & 0xFF) - ((w0 & 0xFF) + 1)
            if sft == 14:
                p['tt'] = (w1 >> 14) & 3
        elif op == 0xDF:
            p['end'] = a
            return p
        elif op in (0xE6, 0xE7, 0xE8, 0xD7, 0xE2, 0xFC, 0xFA, 0xFB, 0xF9, 0xD9, 0xE0):
            pass
        else:
            raise TexError('texture program %08x: unexpected opcode %02X at %08x (%08x %08x)'
                           % (addr, op, a, w0, w1))
        a += 8
    raise TexError('texture program %08x has no G_ENDDL' % addr)


def _c16(v):
    r, g, b = (v >> 11) & 31, (v >> 6) & 31, (v >> 1) & 31
    return ((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2), 255 if v & 1 else 0)


def _ia16(v):
    i, a = v >> 8, v & 0xFF
    return (i, i, i, a)


def decode(ram, addr, tlut=None, hw_dims=False):
    """Return dict(w,h,rgba,indices|None,palette|None,meta...).

    hw_dims: the RDP masks a wrapped/mirrored coordinate to
    2^mask texels and only CLAMPS at the tile size, so with cm & 2 == 0 and
    mask > 0 the texture the hardware shows is 2^mask wide/high, whatever F2
    says (stunt1 8022FD10: tile 8x32, masks 6, UVs 0..64 -> 64 columns on
    screen). With hw_dims=True such an axis is decoded at 2^mask texels by
    hardware addressing: texel (s,t) = byte tmem*8 + t*row + s*bits/8 of the
    loaded block (odd rows ^4 when dxt == 0, as below), which also covers a
    line shorter than 2^masks (s runs on into the next TMEM row). If any of
    those bytes lies beyond what LOADBLOCK loaded (stale TMEM), the tile dims
    are kept and out['hw_dims'] says why. out['tile_w'/'tile_h'] = F2 dims.

    tlut: (address, count) of a TLUT loaded by the CALLER (frame DL) when the
    program itself has no LOADTLUT -- cars: the paint palette is loaded by
    the frame DL right before the body stream (legacy T1 dump: FD10 80384C60
    + F0 073FC000 at 0x80062BE0)."""
    p = parse_program(ram, addr)
    if p['tlut'] is None and tlut is not None:
        p['tlut'] = {'addr': tlut[0], 'count': tlut[1], 'tmem': 256}
        p['tluts'] = [p['tlut']]
        if p['tt'] is None:
            p['tt'] = 2
    if p['load'] is None or p['load']['kind'] != 'block':
        raise TexError('texture program %08x: no LOADBLOCK (load=%r)' % (addr, p['load']))
    t0 = p['tiles'].get(0)
    if not t0 or 'w' not in t0 or 'fmt' not in t0:
        raise TexError('texture program %08x: no render tile 0' % addr)
    img = p['load']['img']
    src = img['addr']
    dxt = p['load']['dxt']
    fmt, size, line, tmem = t0['fmt'], t0['size'], t0['line'], t0['tmem']
    bits = SIZE_BITS[size]
    w, h = t0['w'], t0['h']
    tile_w, tile_h = w, h
    load_bytes = (p['load']['lrs'] + 1) * SIZE_BITS[img['size']] // 8
    hw_note = None
    if hw_dims:
        W = (1 << t0['masks']) if t0['masks'] and not t0['cms'] & 2 else w
        H = (1 << t0['maskt']) if t0['maskt'] and not t0['cmt'] & 2 else h
        if (W, H) != (w, h):
            rb = line * 16 if size == 3 else line * 8
            last = tmem * 8 + (H - 1) * rb + ((W * bits + 7) // 8) - 1
            if size == 3:
                hw_note = 'kept tile dims: 32-bit TMEM split not modelled for %dx%d' % (W, H)
            elif (last | (4 if dxt == 0 else 0)) >= load_bytes:
                hw_note = 'kept tile dims: %dx%d needs byte %d, LOADBLOCK loaded %d' % (W, H, last, load_bytes)
            else:
                return _decode_hw(ram, addr, p, t0, src, dxt, W, H, rb, bits, fmt, size, line, tmem, w, h)
    # 32-bit tiles are split across the two TMEM halves (RG low / BA high), so
    # the render-tile line counts half a row: RDRAM row = line*16 bytes.
    row_bytes = line * 16 if size == 3 else line * 8
    if size == 3 and dxt == 0:
        raise TexError('texture program %08x: pre-interleaved 32-bit texture not modelled' % addr)
    if row_bytes * 8 // bits < w:
        raise TexError('texture program %08x: line %d too short for width %d' % (addr, line, w))
    need = tmem * 8 + row_bytes * h
    if need > load_bytes:
        raise TexError('texture program %08x: tile needs %d B but LOADBLOCK loads %d B' % (addr, need, load_bytes))
    raw = bytearray()
    for r in range(h):
        row = bytearray(ram.rd(src + tmem * 8 + r * row_bytes, row_bytes))
        if dxt == 0 and (r & 1):
            for q in range(0, row_bytes, 8):
                row[q:q + 8] = row[q + 4:q + 8] + row[q:q + 4]
        raw += row
    # texel values per row (only the first w texels of each line)
    vals = []
    for r in range(h):
        rb = raw[r * row_bytes:(r + 1) * row_bytes]
        if bits == 4:
            for x in range(w):
                b = rb[x >> 1]
                vals.append((b >> 4) if (x & 1) == 0 else (b & 15))
        elif bits == 8:
            vals.extend(rb[:w])
        elif bits == 32:
            vals.extend(struct.unpack('>%dI' % w, bytes(rb[:4 * w])))
        else:
            vals.extend(struct.unpack('>%dH' % w, bytes(rb[:2 * w])))
    out = {'w': w, 'h': h, 'fmt': FMT.get(fmt, str(fmt)), 'bits': bits, 'src': src, 'dxt': dxt,
           'line': line, 'tmem': tmem, 'cms': t0['cms'], 'cmt': t0['cmt'], 'masks': t0['masks'],
           'maskt': t0['maskt'], 'indices': None, 'palette': None, 'tlut': None,
           'tile_w': tile_w, 'tile_h': tile_h}
    if hw_note:
        out['hw_dims'] = hw_note
    return _finish(ram, out, p, t0, vals, fmt, bits, addr)


def _decode_hw(ram, addr, p, t0, src, dxt, W, H, rb, bits, fmt, size, line, tmem, tw, th):
    vals = []
    for t in range(H):
        for x in range(W):
            o = tmem * 8 + t * rb + (x * bits) // 8
            if dxt == 0 and (t & 1):
                o ^= 4
            if bits == 4:
                b = ram.rd(src + o, 1)[0]
                vals.append((b >> 4) if (x & 1) == 0 else (b & 15))
            elif bits == 8:
                vals.append(ram.rd(src + o, 1)[0])
            else:
                vals.append(int.from_bytes(ram.rd(src + o, 2), 'big'))
    out = {'w': W, 'h': H, 'fmt': FMT.get(fmt, str(fmt)), 'bits': bits, 'src': src, 'dxt': dxt,
           'line': line, 'tmem': tmem, 'cms': t0['cms'], 'cmt': t0['cmt'], 'masks': t0['masks'],
           'maskt': t0['maskt'], 'indices': None, 'palette': None, 'tlut': None,
           'tile_w': tw, 'tile_h': th, 'hw_dims': 'decoded at 2^mask %dx%d (tile %dx%d)' % (W, H, tw, th)}
    return _finish(ram, out, p, t0, vals, fmt, bits, addr)


def _finish(ram, out, p, t0, vals, fmt, bits, addr):
    rgba = bytearray()
    if fmt == 2:   # CI
        if not p['tlut']:
            raise TexError('texture program %08x: CI texture without LOADTLUT' % addr)
        # TMEM TLUT model: entry e lives at TMEM word 256 + e (one 64-bit word
        # per quadricated entry); a CI4 tile's palette field selects entries
        # 16*pal..16*pal+15. Every LOADTLUT of the program is kept (the car
        # wheel program 8037D9E0 loads banks at tmem 256 AND 272).
        n = 16 if bits == 4 else 256
        first = 16 * t0['pal'] if bits == 4 else 0
        tl = None
        for cand in p.get('tluts', [p['tlut']]):
            tm = cand['tmem'] if cand['tmem'] is not None else 256
            if tm - 256 <= first < tm - 256 + cand['count']:
                tl = cand
        if tl is None:
            raise TexError('texture program %08x: no TLUT covers palette entry %d' % (addr, first))
        base = tl['addr']
        off = first - ((tl['tmem'] if tl['tmem'] is not None else 256) - 256)
        n = min(n, tl['count'] - off)
        pal16 = [ram.u16(base + 2 * (off + i)) for i in range(n)]
        conv = _ia16 if p['tt'] == 3 else _c16
        pal = [conv(v) for v in pal16]
        for v in vals:
            if v >= len(pal):
                raise TexError('texture program %08x: index %d beyond TLUT (%d)' % (addr, v, len(pal)))
            rgba += bytes(pal[v])
        out.update(indices=bytes(vals), palette=pal, tlut={'addr': base, 'count': tl['count'],
                   'type': 'IA16' if p['tt'] == 3 else 'RGBA16', 'offset': off})
    elif fmt == 0 and bits == 32:
        for v in vals:
            rgba += v.to_bytes(4, 'big')
    elif fmt == 0 and bits == 16:
        for v in vals:
            rgba += bytes(_c16(v))
    elif fmt == 3 and bits == 16:
        for v in vals:
            rgba += bytes(_ia16(v))
    elif fmt == 3 and bits == 8:
        for v in vals:
            i = (v >> 4) * 17
            rgba += bytes((i, i, i, (v & 15) * 17))
    elif fmt == 3 and bits == 4:
        for v in vals:
            i = ((v >> 1) * 255) // 7
            rgba += bytes((i, i, i, 255 if v & 1 else 0))
    elif fmt == 4 and bits == 4:
        for v in vals:
            rgba += bytes((v * 17,) * 4)
    elif fmt == 4 and bits == 8:
        for v in vals:
            rgba += bytes((v,) * 4)
    else:
        raise TexError('texture program %08x: unsupported format %s/%d' % (addr, FMT.get(fmt), bits))
    out['rgba'] = bytes(rgba)
    return out
