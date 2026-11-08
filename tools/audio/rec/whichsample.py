"""tools/audio/rec/whichsample.py tasks.bin [first count] — identify the ROM sample
each recorded voice plays by matching its codebook copy (0x100 B at +0x40) to
the codebooks in ROM file 9 (assets/audio/samples.json rom_codebook). Prints,
per sample id: SFD count, codebook-cache addresses, pitch-step range.
Tool-side ROM access only (dev validation); nothing goes into gamecore."""
import json, os, struct, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tasks import read_tasks
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../..'))
ROM = os.environ.get('RUSH_ROM', os.path.join(ROOT, 'San Francisco Rush 2049 (USA).z64'))

def codebook_map():
    rom = open(ROM, 'rb').read()
    m = {}
    for s in json.load(open(os.path.join(ROOT, 'assets/audio/samples.json'))):
        m.setdefault(rom[s['rom_codebook']:s['rom_codebook'] + 0x100], []).append(s['id'])
    return m

def scan(path, first=0, count=1 << 30):
    cb = codebook_map()
    stats = collections.defaultdict(lambda: dict(n=0, tbl=set(), ps=[1 << 30, 0], tasks=[1 << 30, 0]))
    for t in read_tasks(path):
        if t['no'] < first: continue
        if t['no'] >= first + count: break
        mem = t['pre']
        for s in range(t['data_size']):
            sfd = mem[t['data_ptr'] + s * 0xA10]
            for v in range(32):
                vb = sfd[0x10 + v * 0x50:0x60 + v * 0x50]
                if struct.unpack_from('>H', vb, 0x2C)[0]:
                    tbl = struct.unpack_from('>I', vb, 0x40)[0] & 0x1FFFFFFF
                    ids = cb.get(mem.get(tbl, b'')[:0x100], ['?'])
                    st = stats[tuple(ids)]
                    st['n'] += 1; st['tbl'].add(tbl)
                    ps = struct.unpack_from('>H', vb, 0x22)[0]
                    st['ps'] = [min(st['ps'][0], ps), max(st['ps'][1], ps)]
                    st['tasks'] = [min(st['tasks'][0], t['no']), max(st['tasks'][1], t['no'])]
                if struct.unpack_from('>I', vb, 0x44)[0]: break
    return stats

if __name__ == '__main__':
    a = sys.argv[1:]
    st = scan(a[0], int(a[1]) if len(a) > 1 else 0, int(a[2]) if len(a) > 2 else 1 << 30)
    for ids, s in sorted(st.items(), key=lambda kv: -kv[1]['n']):
        print('sample', ','.join(map(str, ids)), 'sfd-voices', s['n'], 'tbl', ','.join('0x%x' % x for x in sorted(s['tbl'])),
              'step %04x..%04x' % tuple(s['ps']), 'tasks %d..%d' % tuple(s['tasks']))
