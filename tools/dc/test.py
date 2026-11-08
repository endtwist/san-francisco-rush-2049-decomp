#!/opt/homebrew/bin/python3.13
"""Checks for the DC arena tools (docs/069). Run: /opt/homebrew/bin/python3.13 tools/dc/test.py"""
import os, sys, json, glob, struct, hashlib
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, 'tools', 'census'))
import lzs, road, dcobjs, dcworlds, dcpath
RAW = os.path.join(ROOT, 'assets', 'dc_cut', 'raw')
fails = 0
def check(ok, msg):
    global fails
    print(('PASS ' if ok else 'FAIL ') + msg); fails += (not ok)

# 1. raw extraction matches the recorded hashes
h = json.load(open(os.path.join(RAW, 'hashes.json')))
bad = [(k, b) for k, v in h.items() for b, e in v.items()
       if hashlib.sha1(open(os.path.join(RAW, b, e['file']), 'rb').read()).hexdigest() != e['sha1']]
check(not bad, 'raw files match hashes.json (%d entries)' % sum(len(v) for v in h.values()))

# 2. N64 resources (ROM) vs Aug DC: PATH byte-identical, ROAD LE->BE byte-exact where sizes match
import restable
img, res = restable.load()
rom = img.rom if hasattr(img, 'rom') else open(os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64'), 'rb').read()
def n64(base, lvl):
    d, _ = restable.decode(rom, res[base + lvl]); return d[:res[base + lvl]['size']]
for n in range(1, 9):
    lvl = 5 + n
    a = lzs.decode(open(os.path.join(RAW, 'aug1', 'DM%dPATH.LZS' % n), 'rb').read())
    check(a == n64(0x9E, lvl), 'DM%dPATH.LZS == N64 route res %d' % (n, 0x9E + lvl))
    a = lzs.decode(open(os.path.join(RAW, 'aug1', 'DM%dROAD.LZS' % n), 'rb').read())
    b = n64(0x8B, lvl)
    if len(a) == len(b):
        check(road.to_be(a) == b, 'DM%dROAD.LZS -> BE == N64 road res %d' % (n, 0x8B + lvl))
    else:
        check(road.detect(a)[0] == '<' and road.detect(b)[0] == '>', 'DM%dROAD both parse (content differs: %d vs %d B)' % (n, len(a), len(b)))
    w = dcworlds.parse(n64(0x78, lvl))
    check(w['big_endian'] and 'GTLD' in w['dirs'], 'N64 placement res %d parses as BE WORLDS' % (0x78 + lvl))

# 3. every LE DM container: strip streams end exactly at the OBJS section end
for p in sorted(glob.glob(os.path.join(RAW, '*', 'DM*.*'))):
    base = os.path.basename(p).split('.')[0]
    if any(s in base for s in ('PATH', 'ROAD', 'WORLDS')): continue
    d = open(p, 'rb').read()
    if p.endswith('.LZS'): d = lzs.decode(d)
    try: e = dcobjs.directory(d)
    except ValueError:
        check(struct.unpack('>I', d[4:8])[0] == 6, '%s is an N64 big-endian container' % p[len(RAW) + 1:]); continue
    ends = [dcobjs.parse_stream(d, o['lods'][0]['off'])[1] for o in dcobjs.objects(d)]
    check(max(ends) == e['OBJS'][0] + e['OBJS'][1] + 4, '%s strips consume OBJS exactly' % p[len(RAW) + 1:])

# 4. converter fidelity vs N64 battle1
g = json.load(open(os.path.join(ROOT, 'assets', 'dc_cut', 'compare', 'dm1_geometry_check.json')))
check(g['dc_centroids_within_1ft'] > 0.95, 'DC Aug DM1 vs N64 battle1: %.1f%% centroids within 1 ft' % (100 * g['dc_centroids_within_1ft']))
print('failures:', fails); sys.exit(1 if fails else 0)
