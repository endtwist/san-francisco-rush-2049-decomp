"""tools/native/venue_counts.py [RESOURCES_DIR] [RDRAM_IMAGE.gz] -- per venue resource (101..119): the placement scenes (PTHD chunk: 36-byte records, keys 68-byte AnimKey records), the number of
spawn keys (key_flags & 1) of scenes with flag 32 (the camera-list scenes) for each detail level, and the spawn keys whose scene name matches
an object descriptor of kind 4 (KIND_BODY), plus the model nodes (OBHD) whose name matches one, and the model-node trees of the placement
files (120..138). Descriptor names from an RDRAM image. The bounds of camera_list (anim_object_start) and of the movcoll body index rest on it."""
import glob, gzip, struct, os, sys
RES = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../Rush2049-Mac/Resources/data/res')
d = gzip.open(sys.argv[2] if len(sys.argv) > 2 else '/private/tmp/native-run-model/dumps/attract/f_000632_00000008.rdram.gz').read()   # an RDRAM image: the descriptor table object_models
W = lambda a: struct.unpack('>I', d[a & 0x7FFFFF:(a & 0x7FFFFF) + 4])[0]
H = lambda a: struct.unpack('>h', d[a & 0x7FFFFF:(a & 0x7FFFFF) + 2])[0]
def cstr(a):
    a &= 0x7FFFFF
    return d[a:d.index(b'\0', a)]
desc = []
for i in range(122):
    b = 0x80117530 + i * 48
    desc.append((cstr(W(b)), H(b + 0x10), struct.unpack('>H', d[(b + 0x12) & 0x7FFFFF:(b + 0x14) & 0x7FFFFF])[0], d[(b + 0x16) & 0x7FFFFF]))
def match(name):
    """the first descriptor whose name is a prefix of `name` (venue_object_spawn_node.c:107-116)"""
    for i, (n, kind, fl, cat) in enumerate(desc):
        if name.startswith(n):
            return i
    return None
for f in sorted(glob.glob(RES + '/1[01][0-9]_geom_*.bin')):
    b = open(f, 'rb').read()
    # the chunk directory: 12-byte entries (key, offset, count) at the end
    dirs = {}
    for o in range(len(b) - 12, max(0, len(b) - 400), -12):
        k = b[o:o + 4]
        if k.isalpha() and k.isupper():
            dirs[k.decode()] = struct.unpack('>II', b[o + 4:o + 12])
    out = [os.path.basename(f)[4:-4]]
    if 'PTHD' in dirs:
        off, n = dirs['PTHD']
        cam = {'low': 0, 'high': 0}
        body = {'low': 0, 'high': 0}
        spawn_all = {'low': 0, 'high': 0}
        for s in range(n):
            r = b[off + s * 36: off + s * 36 + 36]
            name = r[:16].split(b'\0')[0]
            flags, cnt, sid = struct.unpack('>ihh', r[16:24])
            keys = struct.unpack('>I', r[28:32])[0]
            nsp = sum(1 for j in range(cnt) if struct.unpack('>i', b[keys + j * 68 + 0x40: keys + j * 68 + 0x44])[0] & 1)
            m = match(name)
            for lvl, hh in (('low', 0), ('high', 1)):
                use = ((flags & 4) and (flags & 8)) or (hh and (flags & 8)) or ((not hh) and (flags & 4))
                if not use:
                    continue
                spawn_all[lvl] += nsp
                if flags & 32:
                    cam[lvl] += nsp
                if m is not None and desc[m][1] == 4:
                    body[lvl] += nsp
        out.append('scenes %d spawnkeys %s cam32 %s bodyscene %s' % (n, spawn_all, cam, body))
    if 'OBHD' in dirs:
        off, n = dirs['OBHD']
        nb = 0
        for i in range(n):
            name = b[off + i * 88: off + i * 88 + 16].split(b'\0')[0]
            m = match(name)
            if m is not None and desc[m][1] == 4:
                nb += 1
        out.append('models %d bodymodels %d' % (n, nb))
    print(' | '.join(out))
print('body descriptors:', [(i, n) for i, (n, k, fl, c) in enumerate(desc) if k == 4])

print('--- place files: model nodes reachable from node 0 (sibling / child), names matching a descriptor / a body descriptor')
for f in sorted(glob.glob(RES + '/1[23][0-9]_place_*.bin')):
    b = open(f, 'rb').read()
    base = struct.unpack('>I', b[12:16])[0]
    N = (len(b) - base) // 104
    seen, stack, nb, nall, names = set(), [0], 0, 0, {}
    while stack:
        i = stack.pop()
        if i < 0 or i in seen or i >= N:
            continue
        seen.add(i)
        r = b[base + i * 104: base + i * 104 + 104]
        name = r[:16].split(b'\0')[0]
        sib, child = struct.unpack('>hh', r[0x44:0x48])
        m = match(name)
        if m is not None:
            nall += 1
            if desc[m][1] == 4:
                nb += 1
                names[desc[m][0]] = names.get(desc[m][0], 0) + 1
        stack += [sib, child]
    print(os.path.basename(f)[4:-4], 'nodes', len(seen), 'of', N, 'descriptor matches', nall, 'body', nb, names)
