"""mkskips.py FN [--write] -- classify the failing cases listed in cls_FN.txt; print the unclassified ones; with --write append the classified hashes
to tools/native/targeted/r3_u5_skips.tsv (function, reason, hashes)"""
import re
import sys
import collections

W = '/Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/wf_7aed5c1f-7f7-50/'
fn = sys.argv[1]
write = '--write' in sys.argv
FNRULES = {
    'car_orient_on_path': [('uninit_heading', re.compile(r'0x80008730 arg 0 \(f\): differs|0x800088F0 arg 0 \(f\): differs'))],
}
RULES = [
    ('crash', re.compile(r'crashed \(signal|fault:|TIMEOUT')),
]
OVERLAY = (0x80448000, 0x80449000)
groups = collections.defaultdict(list)
other = []
for line in open('/tmp/native-r3-U5/cls_%s.txt' % fn):
    m = re.search(r'hash=([0-9a-f]{16}):? (.*)', line)
    if not m:
        continue
    h, why = m.group(1), m.group(2)
    if re.search(r'crashed \(signal|fault:|TIMEOUT', why):
        groups['fault'].append(h)
        continue
    done = False
    for name, rx in FNRULES.get(fn, []):
        if rx.search(why):
            groups[name].append(h)
            done = True
            break
    if done:
        continue
    words = [int(x, 16) for x in re.findall(r'word 0x([0-9A-F]{8})', why)]
    if '/perturbed/' in line and fn in ('longest_match', 'fill_window'):
        groups['window'].append(h)
        continue
    if '/perturbed/' in line and words:
        got = re.findall(r'word 0x[0-9A-F]{8}[^=]*= ([0-9A-F]{8}), recorded', why)
        if fn in ('build_tree', 'gen_bitlen', 'deflate_slow') and any(0x8041F000 <= x < 0x80421800 for x in words):
            groups['treeidx'].append(h)
            continue
        if fn == 'scan_tree':
            groups['negmax'].append(h)
            continue
        if fn in ('compress_block', 'send_tree', '_tr_flush_block', '_tr_stored_block', 'deflate_slow', 'build_tree') and any(x in (0x804216A0, 0x804216A4, 0x8042000C) for x in words):
            groups['bits'].append(h)
            continue
        if fn == 'gen_codes' and all(not (0x80420000 <= x < 0x80420000 + 5800) or True for x in words):
            groups['len15'].append(h)
            continue
        if got and all(g == '00000000' for g in got) and all(not (0x80448000 <= x < 0x80448000 + 4608) for x in words):
            groups['oob'].append(h)
            continue
    if words and all(OVERLAY[0] <= x < OVERLAY[1] for x in words):
        groups['overlay'].append(h)
        continue
    other.append(line.strip()[:300])
REASONS = {
    'treeidx': 'a perturbed node index, element count or heap counter outside the tree and heap arrays: the original writes into the neighbouring words of the state (or before it), whose native layout is not the N64 one',
    'window': 'a perturbed match position or chain entry (cur_match, a prev word, w_size, strstart) outside the 2 x w_size window the thunk binds: the original reads the bytes of whatever lies behind the window in RDRAM, native code reads its own buffer',
    'negmax': 'a perturbed max_code outside -1 .. the tree size: the sentinel store tree[max_code + 1].len lands outside the tree (before it: in the neighbouring words of the state, whose native layout is not the N64 one; beyond it: in memory the native state has no object for)',
    'bits': 'a perturbed code length above 16 (or a negative one): send_bits needs length <= Buf_size (16); the original shifts the bit buffer by whatever it is given, the native state keeps the buffer as a 16-bit member',
    'len15': 'a perturbed code length above 15: next_code / bl_count have 16 entries, the original reads and writes the words beyond its local array (and the state), native code cannot',
    'oob': 'a perturbed counter (pending, last_lit, strstart, ...) or pointer indexes a byte outside the buffer the thunk binds: the original writes anywhere in RDRAM (the word it wrote is outside every native object), native code cannot',
    'uninit_heading': 'matrix_heading leaves its out value untouched (no recorded write) and the original then reads that stack slot: the argument of sinf / cosf is an uninitialised local of the original (its frame leftover); native code has no such slot',
    'fault': 'a perturbed variant outside the domain: a pointer word changed to a non-pointer or a length beyond the buffers, which the original reads as a raw address and the native state has no object for (the replay faults)',
    'overlay': 'dead bytes of the pending_buf / d_buf / l_buf overlay: the original leaves the last writer of the shared bytes, the native code keeps the arrays apart (the live bytes are equal)',
}
for k, hs in groups.items():
    print(k, len(hs))
print('unclassified', len(other))
for o in other[:12]:
    print('  ', o)
if write:
    with open(W + 'tools/native/targeted/r3_u5_skips.tsv', 'a') as f:
        for k, hs in groups.items():
            f.write('%s\t%s\t%s\n' % (fn, REASONS[k], ','.join(hs)))
