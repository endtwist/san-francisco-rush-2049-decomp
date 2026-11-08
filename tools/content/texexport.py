#!/usr/bin/env python3
"""Shared texture export for venues and cars (docs/062).

Input: the walker's decoded tiles (key -> rdp.RDPState.decode_tile dict).
Output per key K (K = rdp.texture_key, 16 hex digits):
  app:    <res_dir>/<K>.png = Rush2049-Mac/Resources/textures/<K>.png (the single
          resources folder; one file per key, shared by every asset using it);
          manifest entry 'png': 'textures/<K>.png'
  no app: <stage_rgba>/<name>_tex_<K>.rgba (w*h RGBA8888), manifest 'file'
  assets: <asset_dir>/textures/<name>_tex_<K>.png
manifest[K] = {file, w, h, cms, cmt (EFFECTIVE address modes the app/GLB
sampler must use: 0 wrap, 1 mirror, 2 clamp -- clamp also when the tile mask
is 0, RDP rule), tile_cms/tile_cmt (raw G_SETTILE bits), masks/maskt,
shifts/shiftt, tile_w/tile_h (G_SETTILESIZE rectangle), tile, pal, fmt, bits,
src/tmem/line/dxt (the TMEM load that filled the tile: RDRAM source, word
offset of the tile inside that load), tlut/tlut_type/tlut_first, mips (keys of
the LOD tiles tile+1..tile+level when the draw has TEXTLOD on), sha1, rice}.
Mip tiles are written as PNG under assets only and listed in <name>_mips.json.
"""
import hashlib, json, os
from collections import Counter
import glb


def entry(name, k, d):
    e = {'file': '%s_tex_%s.rgba' % (name, k), 'w': d['w'], 'h': d['h'], 'fmt': d['fmt'], 'bits': d['bits'],
         'cms': d['mode_s'], 'cmt': d['mode_t'], 'tile_cms': d['cms'], 'tile_cmt': d['cmt'],
         'masks': d['masks'], 'maskt': d['maskt'], 'shifts': d['shifts'], 'shiftt': d['shiftt'],
         'tile_w': d['tile_w'], 'tile_h': d['tile_h'], 'tile': d['tile'], 'pal': d['pal'],
         'src': '%08X' % d['src'], 'tmem': d['tmem'], 'line': d['line'], 'dxt': d['dxt'],
         'sha1': hashlib.sha1(d['rgba']).hexdigest(), 'key': k}
    if d.get('foreign_texels') or d.get('unknown_texels'):
        e['foreign_texels'] = d['foreign_texels']
        e['unknown_texels'] = d['unknown_texels']
    if d['tlut']:
        e.update(tlut='%08X' % d['tlut']['addr'], tlut_type=d['tlut']['type'], tlut_first=d['tlut']['first'])
    return e


def rice_check(rice, d, ram):
    """Rice verdict for the effective image and, when it differs from the
    G_SETTILESIZE rectangle (wrap period 2^mask > tile), for that rectangle
    too (Rice files textures by tile size or mask size). A match on either is
    'exact'/'crop'; otherwise a mismatch on either wins."""
    res = [rice.check(d, ram) + (None,)]
    if 'tile_view' in d:
        tv = dict(d)
        tv.update(d['tile_view'])
        res.append(rice.check(tv, ram) + ('tile-size view %dx%d' % (tv['w'], tv['h']),))
    for want in ('exact', 'crop', 'mismatch', 'indices'):
        for r in res:
            if r[0] == want:
                return r
    return res[0]


def glb_info(d):
    return {'w': d['w'], 'h': d['h'], 'rgba': d['rgba'], 'cms': d['mode_s'], 'cmt': d['mode_t']}


def write(name, textures, tris, res_dir, asset_dir, rice=None, ram=None, stage_rgba=None):
    """-> (manifest, mips manifest, rice Counter, glb texinfo, failures)."""
    used = sorted({t['tex'] for t in tris if t['tex'] in textures})
    mips_of = {}
    for t in tris:
        if t['tex'] in textures and t.get('mips'):
            mips_of.setdefault(t['tex'], set()).add(tuple(m or '' for m in t['mips']))
    os.makedirs(os.path.join(asset_dir, 'textures'), exist_ok=True)
    if res_dir:
        os.makedirs(res_dir, exist_ok=True)
    if stage_rgba:
        os.makedirs(stage_rgba, exist_ok=True)
    man, mipman, rres, info = {}, {}, Counter(), {}
    for k in used:
        d = textures[k]
        stem = '%s_tex_%s' % (name, k)
        pngb = glb.png_bytes(d['rgba'], d['w'], d['h'])
        if res_dir:
            rp = os.path.join(res_dir, k + '.png')
            if not os.path.exists(rp) or open(rp, 'rb').read() != pngb:
                open(rp, 'wb').write(pngb)
        if stage_rgba:
            open(os.path.join(stage_rgba, stem + '.rgba'), 'wb').write(d['rgba'])
        open(os.path.join(asset_dir, 'textures', stem + '.png'), 'wb').write(pngb)
        e = entry(name, k, d)
        if res_dir:
            del e['file']
            e['png'] = 'textures/%s.png' % k
        chains = sorted(mips_of.get(k, ()))
        if chains:
            e['mips'] = [m for m in chains[0]]
            if len(chains) > 1:
                e['mips_variants'] = [list(c) for c in chains]
        if rice:
            v, f, alpha, note = rice_check(rice, d, ram)
            rres[v] += 1
            e['rice'] = v if not f else '%s:%s' % (v, f)
            if note:
                e['rice_note'] = note
            if v == 'exact' and d['indices'] is not None:
                e['rice_alpha'] = alpha or 'not compared'
        man[k] = e
        info[k] = glb_info(d)
    for k in used:
        for m in man[k].get('mips', []):
            if not m or m in mipman or m in man:
                continue
            d = textures[m]
            stem = '%s_mip_%s' % (name, m)
            open(os.path.join(asset_dir, 'textures', stem + '.png'), 'wb').write(glb.png_bytes(d['rgba'], d['w'], d['h']))
            e = entry(name, m, d)
            e['file'] = stem + '.png'
            if rice:
                v, f, alpha, note = rice_check(rice, d, ram)
                e['rice'] = v if not f else '%s:%s' % (v, f)
            mipman[m] = e
    return man, mipman, rres, info


def clean(dirpath, prefix, keep_suffixes=('.rgba', '.png')):
    """Remove previously exported <prefix>* texture files (keys changed format)."""
    if not os.path.isdir(dirpath):
        return 0
    n = 0
    for f in os.listdir(dirpath):
        if f.startswith(prefix) and f.endswith(keep_suffixes):
            os.remove(os.path.join(dirpath, f))
            n += 1
    return n
