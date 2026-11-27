#!/usr/bin/env python3
"""tools/native/model_pointer_check.py -- does every pointer word of the reference image name data that one member of the native model holds?

The native state model (tools/native/native_layout.tsv, native_raw.tsv) cuts RDRAM into roots (globals: a scalar, an array of scalars or an
array of records) and heap records. A pointer word of the game becomes a native pointer through nat_map_host, which only knows member
boundaries: an address inside a member element, or bytes the model holds as host-order words while the code reads them as bytes (a name
string inside an array of u32 or of 3-byte records) give a token or stale residue, and the lookup through it fails. This tool reads images
of the reference build (the original port, big-endian RDRAM, one per state change and every 3000 fields of each recorded session: see
--make-images) and checks

  forward  every pointer word of the image: the `ptr` members and roots of the model (globals, the records of record arrays, and the heap
           records typed pointers reach, recursively), and every u32 / s32 word that points at a NUL-terminated name string (also the
           words of the untyped runs, native_raw.tsv, in the last image of each session):
             mid        the target is no member boundary of the root it falls in (nat_map_host gives no member)
             str_kind   the target is a name string held by a member that is not a byte array (the bytes become host-order words)
             str_span   the string runs past the end of the byte member that holds it
             typed      a typed pointer (target struct T) names a root of another shape that cannot hold a T there
             short      the target is an element place just past a root array's declared end (its stride, before the next root): the
                        array's count is too small
  reverse  every root array: the original code's indexed accesses into it (tools/refactor/scan.py over the reference tree) use its stride,
           and no pointer of any image names data inside it that is not one of its elements (the forward findings, per root)
             stride     an indexed access anchored in the root steps by a stride that is no multiple of the root's element stride
             overlap    forward findings whose target lies in the root (the root covers data that is not its elements)

  python3 tools/native/model_pointer_check.py --images DIR [--scan TSV] [--md OUT.md]
      DIR: one sub-directory per session, holding f_<field>_<state>.rdram.gz images
  python3 tools/native/model_pointer_check.py --make-images DIR --ref-bin RUN_BIN --resources RES
      runs the 22 recorded sessions (tools/refactor/gram.py) on a reference runner whose harness writes the images
      (RUN_MODEL_DUMP=PREFIX, RUN_MODEL_DUMP_EVERY=N: see the evidence file for the patch)
Exit status 1 when a forward finding or a reverse finding is left.
"""
import argparse
import bisect
import collections
import gzip
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
RD = 0x80000000
RDRAM = 0x800000
SCALAR_W = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'f32': 4, 'ptr': 4, 'fn': 4, 'u64': 8, 's64': 8, 'f64': 8}


class Model:
    def __init__(self, root):
        rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(root, 'tools/native/native_layout.tsv')) if not l.startswith('#')][1:]
        self.mem = collections.defaultdict(list)
        self.roots = []
        for r in rows:
            if r[0] == 'root' and not r[2]:
                self.roots.append(dict(name=r[1], base=int(r[3], 16), width=int(r[5]), count=int(r[6]), es=int(r[7]), kind=r[9], type=r[10]))
            elif r[0] == 'member':
                self.mem[r[1]].append(dict(name=r[2], off=int(r[3], 16), width=int(r[5]), count=int(r[6]), es=int(r[7]), kind=r[9], target=r[10],
                                         fn=':fn ' in r[11]))
        for r in self.roots:
            r['end'] = r['base'] + r['count'] * r['es']
        self.roots.sort(key=lambda r: r['base'])
        self.starts = [r['base'] for r in self.roots]
        self.ends_prefix = []
        hi = 0
        for r in self.roots:
            hi = max(hi, r['end'])
            self.ends_prefix.append(hi)
        self.size = {}
        for l in open(os.path.join(root, 'game/native/native_layout.c')):
            m = re.match(r'\s*\{ "(\w+)", (\d+), sizeof\(\w+\), \d+, \d+, \d+, \d+ \},', l)
            if m:
                self.size[m.group(1)] = int(m.group(2))
        self.bounds = {}
        for t, ms in self.mem.items():
            b = {0: None}
            for m in ms:
                if m['kind'] == 'bytes':
                    b[m['off']] = m
                else:
                    for j in range(m['count']):
                        b[m['off'] + j * m['es']] = m
            self.bounds[t] = b
        self.callbacks = set(int(a, 16) for a in re.findall(r'\{ (0x[0-9A-F]{8})u, \(NatAnyFn\)', open(os.path.join(root, 'game/native/nat_callbacks.c')).read()))
        self.raw = []
        for l in open(os.path.join(root, 'tools/native/native_raw.tsv')):
            if l.startswith('0x'):
                f = l.split('\t')
                self.raw.append((int(f[0], 16), int(f[0], 16) + int(f[1])))
        self.raw.sort()
        self.raw_starts = [a for a, _ in self.raw]

    def roots_at(self, p):
        """the roots whose range holds p, the latest base first (the order nat_map_host tries them in)"""
        out = []
        i = bisect.bisect_right(self.starts, p) - 1
        while i >= 0 and self.ends_prefix[i] > p:
            r = self.roots[i]
            if r['base'] <= p < r['end']:
                out.append(r)
            i -= 1
        return out

    def root_at(self, p):
        rs = self.roots_at(p)
        return rs[0] if rs else None

    def boundary(self, r, p):
        rem = (p - r['base']) % r['es']
        return rem in self.bounds.get(r['type'], {0: None}) if r['kind'] == 'struct' else rem == 0

    def leaf_width(self, r, a):
        """the width of the member element of root r that starts at a (None: no element starts there)"""
        if not r['base'] <= a < r['end']:
            return None
        rem = (a - r['base']) % r['es']
        if r['kind'] != 'struct':
            return r['width'] if rem == 0 else None
        m = self.bounds.get(r['type'], {}).get(rem)
        return None if m is None else (m['width'] if m['kind'] != 'bytes' else -1)

    def leaves(self, t, seen=()):
        """(offset, width) of every member element of record type t"""
        out = []
        for m in self.mem.get(t, []):
            if m['kind'] == 'bytes':
                continue
            for j in range(m['count']):
                out.append((m['off'] + j * m['es'], m['width']))
        return out

    def in_raw(self, p):
        i = bisect.bisect_right(self.raw_starts, p) - 1
        return i >= 0 and self.raw[i][0] <= p < self.raw[i][1]

    def member_at(self, t, rem):
        """the member of record type t whose element range holds byte rem, its element start"""
        for m in self.mem.get(t, []):
            n = m['count'] if m['kind'] != 'bytes' else 1
            span = (n - 1) * m['es'] + (m['width'] if m['kind'] != 'bytes' else m['count'])
            if m['off'] <= rem < m['off'] + span:
                return m
        return None


# Findings that are the model's design, not defects (checked against the original code and the native code; the reason is printed with them)
EXPECTED = {
    ('mid', 'dma_list_done'): 'a message queue: the native queues are platform handles (nat_queues.h NAT_Q_DMA), not model state',
    ('str_span', 'code_symbols.chars'): 'a 32-character table the code indexes (code_string_encode: chars[acc & 31]), never read as a string',
    ('typed', 'camera_list_ptrs.camera'): 'a view: the level pool records are LevelObject, Target and AnimObj to different callers (nat_level_obj.h; native_ser.c dormant views)',
    ('typed', 'level_objects.ctrl'): 'a view: a venue object of the level pool is a Target, whose data word (+0x70, LevelObject.ctrl of the same record) names its category record; category 0 records are venue_static_spin (AngleVec), not an AnimCtl (nat_level_obj.h)',
}


def cstring(img, p):
    o = p - RD
    s = img[o:o + 128]
    if b'\0' not in s:
        return 0
    n = s.index(b'\0')
    if n < 4 or not all(32 <= x < 127 for x in s[:n]):
        return 0
    return n + 1


def word(img, a):
    o = a - RD
    return struct.unpack('>I', img[o:o + 4])[0]


def words_of(model, base, t, count, es, src):
    """(source, address, kind, target) of every word member of `count` records of type t at base"""
    for k in range(count):
        for m in model.mem.get(t, []):
            if m['kind'] in ('ptr', 'u32', 's32') and m['width'] == 4:
                for j in range(m['count']):
                    yield ('%s.%s' % (src, m['name']), base + k * es + m['off'] + j * m['es'], m['kind'], m['target'] or None, m['fn'])


def check_image(model, img, findings, where, heap_cap=20000, raw_words=False):
    todo = []
    if raw_words:
        # the untyped runs (native_raw.tsv): static records the model does not type (the track data's flipbook frames, ...) whose words
        # point at name strings; a string a typed root holds in a word member is read as host-order words (only the str checks apply:
        # a raw word that is no pointer to a name is a number)
        for lo, hi in model.raw:
            for a in range((lo + 3) & ~3, hi - 3, 4):
                todo.append(('raw 0x%08X' % a, a, 'u32', None, False))
    for r in model.roots:
        if r['kind'] in ('ptr', 'u32', 's32') and r['width'] == 4:
            for k in range(r['count']):
                todo.append((r['name'], r['base'] + k * r['es'], r['kind'], None, False))
        elif r['kind'] == 'struct':
            todo.extend(words_of(model, r['base'], r['type'], r['count'], r['es'], r['name']))
    seen_heap = set()
    i = 0
    while i < len(todo):
        src, a, kind, target, fn = todo[i]
        i += 1
        p = word(img, a)
        if not (RD <= p < RD + RDRAM) or p == RD:
            continue
        if fn and p in model.callbacks:
            continue        # the function of a member that is a union with a function pointer (nat_callbacks)
        sl = cstring(img, p)
        if kind != 'ptr' and not sl:
            continue        # a u32 that is no pointer to a name: a number
        rs = model.roots_at(p)
        r = next((x for x in rs if model.boundary(x, p)), rs[0] if rs else None)   # nat_map_host: the first root that resolves p
        if r is None:
            # short: a typed pointer to record type T names an element place just past the declared end of a root array of T (its stride from the
            # root's base, before the next root): the data continues the array, so the root's count is too small (tex_anim_rows was 60 of 62; tex_anim_init then ran into the next root)
            # (byte arrays are strings and byte tables: the next string starting right after one is no element of it; RAW runs hold their own bytes)
            prev = max((x for x in model.roots if x['count'] > 1 and x['end'] <= p), key=lambda x: x['end'], default=None)
            if prev is not None and (prev['es'] <= 1 or prev['kind'] in ('u8', 's8', 'bytes') or model.in_raw(p)):
                prev = None
            if prev is not None and (p - prev['base']) % prev['es'] == 0 and p - prev['end'] < 64 * prev['es'] and \
                    not any(prev['end'] <= x['base'] <= p for x in model.roots if x is not prev) and \
                    prev['kind'] == 'struct' and target == prev['type']:      # a typed pointer to the root's record type: nothing else can be meant
                findings[('short', src, prev['name'])].append((where, a, p, '%s (x%d, ends 0x%08X)' % (prev['name'], prev['count'], prev['end']),
                                                               'element %d' % ((p - prev['base']) // prev['es'])))
            if model.in_raw(p):
                continue
            if target and target in model.mem and (target, p) not in seen_heap and len(seen_heap) < heap_cap:
                seen_heap.add((target, p))
                todo.extend(words_of(model, p, target, 1, 0, 'heap %s' % target))
            continue
        off = p - r['base']
        rem = off % r['es']
        tname = r['type'] if r['kind'] == 'struct' else r['kind']
        if r['kind'] == 'struct':
            mm = model.member_at(r['type'], rem)
            ok = rem in model.bounds.get(r['type'], {0: None})
            holder_kind = mm['kind'] if mm else None
            if mm:
                if mm['kind'] == 'bytes':
                    holder_end = r['base'] + off - rem + mm['off'] + mm['count']
                else:
                    holder_end = r['base'] + off - rem + mm['off'] + mm['count'] * mm['es']
            else:
                holder_end = p
        else:
            ok = rem == 0
            holder_kind = r['kind']
            holder_end = r['end']
        tgt = '%s (%s x%d)' % (r['name'], tname, r['count'])
        if not ok:
            findings[('mid', src, r['name'])].append((where, a, p, tgt, rem))
        if ok and kind == 'ptr' and target and target in model.mem and not (r['kind'] == 'struct' and r['type'] == target and rem == 0):
            # a typed pointer into a root of another shape: every member element of the target record must start a member element of the
            # same width in that root (a record the root splits over two roots, or holds in narrower / wider members, is no T there)
            bad = [(o, w) for o, w in model.leaves(target) if model.leaf_width(r, p + o) != w]
            if bad:
                findings[('typed', src, r['name'])].append((where, a, p, tgt + ' <- %s' % target, 'target +0x%X (%d bytes) not a member of the root' % bad[0]))
        if sl and ok and not (kind == 'ptr' and target and target in model.size):   # a typed record pointer names a record, not a name
            if holder_kind not in ('u8', 's8', 'bytes'):
                findings[('str_kind', src, r['name'])].append((where, a, p, tgt, img[p - RD:p - RD + sl - 1].decode()))
            elif p + sl > holder_end:
                findings[('str_span', src, r['name'])].append((where, a, p, tgt, img[p - RD:p - RD + sl - 1].decode()))


def inner_offsets(model, r):
    """the offsets inside one element of root r where a member element starts, and the element strides of its members"""
    if r['kind'] != 'struct':
        return {0}, {r['es']}
    offs, ess = set(), set()
    for m in model.mem.get(r['type'], []):
        n = m['count'] if m['kind'] != 'bytes' else 1
        for j in range(n):
            offs.add(m['off'] + j * m['es'])
        ess.add(m['es'] if m['kind'] != 'bytes' else 1)
    return offs, ess


def stride_explained(model, r, anchor, strides, terms):
    """an indexed access whose stride is no multiple of the root's: the scanner's artefacts (checked against the original code at c6757b7a)
       B  the anchor is index 0 of a table the code never reads at 0: the address of index 1 is a member element of the root it falls in,
          whose stride divides the access stride
       A  the scanner merged unknown index terms (`?...`) into one: the stride is whole elements plus an offset inside an element that steps
          by a member's element stride (12 * n + 4 * m reads as 16)
       C  a stride below the element stride inside one element: the walk of a member array of that stride, or of a record whose members
          all have that width and tile it"""
    big = max(strides)
    nxt = anchor + big
    for q in model.roots_at(nxt):
        if (big % q['es'] == 0 or model.boundary(q, nxt)) and q is not r:
            return True
    offs, ess = inner_offsets(model, r)
    if '?' in terms and big > r['es']:
        rest = big % r['es']
        if any(rest % e == 0 for e in ess if e) or rest in offs:
            return True
    if big < r['es']:
        rem = (anchor - r['base']) % r['es']
        if r['kind'] == 'struct':
            for m in model.mem.get(r['type'], []):
                if m['kind'] != 'bytes' and m['es'] == big and m['off'] <= rem < m['off'] + m['count'] * m['es']:
                    return True
            ms = [m for m in model.mem.get(r['type'], []) if m['kind'] != 'bytes']
            # D  a member array of records, which native_layout.tsv flattens into one row per element (pos[0].v, pos[1].v, ...): the
            #    stride is the spacing of consecutive elements
            arrays = collections.defaultdict(list)
            for m in ms:
                k = re.match(r'(\w+)\[(\d+)\]\.(.*)$', m['name'])
                if k:
                    arrays[(k.group(1), k.group(3))].append(m['off'])
            for offs_ in arrays.values():
                offs_.sort()
                if len(offs_) > 1 and all(b - a == big for a, b in zip(offs_, offs_[1:])):
                    return True
            if ms and all(m['width'] == big and m['es'] == big for m in ms) and sum(m['count'] * m['width'] for m in ms) == r['es']:
                return True
    return False


def reverse_stride(model, scan_path):
    out = collections.defaultdict(list)
    if not scan_path or not os.path.exists(scan_path):
        return out
    op = gzip.open if scan_path.endswith('.gz') else open
    with op(scan_path, 'rt') as f:
        hdr = f.readline().rstrip('\n').split('\t')
        ix = {k: i for i, k in enumerate(hdr)}
        for l in f:
            c = l.rstrip('\n').split('\t')
            if c[ix['cls']] != 'indexed' or c[ix['kind']] not in ('ld', 'st'):
                continue
            try:
                anchor = int(c[ix['anchor']], 16)
                addr = int(c[ix['addr']], 16)
                strides = [int(s) for s in c[ix['stride']].split(',') if s]
            except ValueError:
                continue
            strides = [x for x in strides if x > 1]      # stride 1: an index the code scaled itself (a byte offset), no evidence
            r = model.root_at(anchor)
            if not strides or r is None or r['count'] < 2 or any(x % r['es'] == 0 for x in strides):
                continue        # the outer index steps by whole elements (the others index inside an element)
            if stride_explained(model, r, anchor, strides, c[ix['terms']]):
                continue
            out[r['name']].append('%s:%s %s stride %s (root stride %d)' % (c[ix['file']], c[ix['line']], c[ix['func']],
                                                                            ','.join(map(str, strides)), r['es']))
    return out


def make_images(a):
    sys.path.insert(0, os.path.join(ROOT, 'tools/refactor'))
    import gram
    for kind, name, args in gram.sessions(['modes', 'playthru', 'pak']):
        d = os.path.join(a.make_images, name)
        os.makedirs(d, exist_ok=True)
        env = dict(os.environ, PP_STUB_QUIET='1', RUN_MODEL_DUMP=d + '/f', RUN_MODEL_DUMP_EVERY=str(a.every))
        with open(d + '/run.log', 'w') as lo, open(d + '/run.err', 'w') as le:
            subprocess.run([a.ref_bin, '--resources', a.resources, '--other', os.path.join(ROOT, 'tools/playable/other_lanes.txt')] + args +
                           ['--timeout', '1800'], stdout=lo, stderr=le, env=env)
        print(name, len([f for f in os.listdir(d) if f.endswith('.gz')]), 'images', flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--images')
    ap.add_argument('--scan', help='tools/refactor/scan.py output over the reference tree (reverse stride check)')
    ap.add_argument('--md')
    ap.add_argument('--make-images')
    ap.add_argument('--ref-bin')
    ap.add_argument('--resources')
    ap.add_argument('--every', type=int, default=3000)
    a = ap.parse_args()
    if a.make_images:
        make_images(a)
        return 0
    if not a.images:
        ap.error('--images DIR is needed: the reference images to check (one sub-directory per session; --make-images DIR writes them)')
    if not os.path.isdir(a.images):
        ap.error('--images %s: no such directory' % a.images)
    model = Model(ROOT)
    findings = collections.defaultdict(list)
    sessions = sorted(os.listdir(a.images))
    nimg = 0
    fields = {}
    for s in sessions:
        d = os.path.join(a.images, s)
        if not os.path.isdir(d):
            continue
        imgs = sorted(f for f in os.listdir(d) if f.endswith('.rdram.gz'))
        fields[s] = [f.split('_')[1].lstrip('0') or '0' for f in imgs]
        for f in imgs:
            img = gzip.open(os.path.join(d, f)).read()
            m = re.match(r'f_(\d+)_([0-9A-F]+)', f)
            check_image(model, img, findings, '%s@%d(%s)' % (s, int(m.group(1)), m.group(2)), raw_words=(f == imgs[-1]))
            nimg += 1
    stride = reverse_stride(model, a.scan)
    overlap = collections.defaultdict(set)
    for (k, src, tr), v in findings.items():
        if (k, src) not in EXPECTED:
            overlap[tr].add(k)
    L = []
    L.append('# Native model pointer check (tools/native/model_pointer_check.py)\n')
    L.append('Images: %d reference images (the original port, c6757b7a) of %d recorded sessions, one 30 fields after every game-state change '
             'and every 3000 fields. Model: tools/native/native_layout.tsv (%d roots), native_raw.tsv.\n' % (nimg, len(fields), len(model.roots)))
    L.append('| session | image fields |\n|---|---|')
    for s in sessions:
        if s in fields:
            L.append('| %s | %s |' % (s, ' '.join(fields[s])))
    L.append('\n## Forward: pointer words whose target no member holds\n')
    L.append('| check | pointer word | target root | images | first image | example |\n|---|---|---|---|---|---|')
    for (k, src, tr), v in sorted(findings.items()):
        w, a_, p, tgt, ex = v[0]
        if (k, src) in EXPECTED:
            ex = (ex if isinstance(ex, str) else 'rem %d' % ex) + '; ' + EXPECTED[(k, src)]
        L.append('| %s | %s (0x%08X) | %s | %d | %s | -> 0x%08X %s |' % (k, src, a_, tgt, len(v), w, p, ex if isinstance(ex, str) else 'rem %d' % ex))
    if not findings:
        L.append('| (none) | | | | | |')
    L.append('\n## Reverse: roots the original code or the image disagree with\n')
    L.append('| root | check | evidence |\n|---|---|---|')
    nrev = 0
    for name in sorted(set(stride) | set(overlap)):
        if name in stride:
            ev = sorted(set(stride[name]))
            L.append('| %s | stride | %s%s |' % (name, '; '.join(ev[:4]), ' (+%d)' % (len(ev) - 4) if len(ev) > 4 else ''))
            nrev += 1
        if name in overlap:
            L.append('| %s | overlap | forward findings %s |' % (name, ', '.join(sorted(overlap[name]))))
            nrev += 1
    if not nrev:
        L.append('| (none) | | |')
    text = '\n'.join(L) + '\n'
    if a.md:
        open(a.md, 'w').write(text)
    print(text)
    print('forward findings: %d, reverse findings: %d' % (len(findings), nrev))
    left = [k for k in findings if (k[0], k[1]) not in EXPECTED]
    print('left (not by design): %d' % len(left))
    return 1 if left or nrev else 0


if __name__ == '__main__':
    sys.exit(main())
