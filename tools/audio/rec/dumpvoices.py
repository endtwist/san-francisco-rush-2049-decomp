"""tools/audio/rec/dumpvoices.py tasks.bin TASKNO... — print the SFD voices of recorded tasks."""
import struct, sys
from tasks import read_tasks
want = set(int(x) for x in sys.argv[2:])
for t in read_tasks(sys.argv[1]):
    if t['no'] not in want: continue
    for s in range(t['data_size']):
        a = t['data_ptr'] + s * 0xA10; sfd = t['pre'][a]
        cnt, idx, mask, st, fx = struct.unpack_from('>HHIII', sfd, 0)
        print('task', t['no'], 'song', t['song'], 'sfd', s, 'cnt', cnt, 'idx', idx, 'mask %08x' % mask, 'state %x fx %x' % (st, fx))
        S = t['pre'].get(st & 0x1fffffff)
        if S: print('  state+100', S[0x100:0x120].hex())
        if fx: print('  fx', t['pre'].get(fx & 0x1fffffff, b'')[:0x40].hex())
        for v in range(32):
            vb = sfd[0x10 + v * 0x50:0x60 + v * 0x50]
            env = struct.unpack_from('>4i', vb, 0); step = struct.unpack_from('>4i', vb, 0x10)
            pq, ps = struct.unpack_from('>HH', vb, 0x20)
            c0 = struct.unpack_from('>IIHH', vb, 0x24); c1 = struct.unpack_from('>IIHH', vb, 0x30)
            tbl, out, endp, rst, u4c, u4e = struct.unpack_from('>IIHHHH', vb, 0x40)
            if c0[2] or out:
                print('  v%2d env %s step %s pq %04x ps %04x c0 %x/%x %d/%d c1 %x/%x %d/%d fr %s sk %s tbl %x out %x end %d rst %04x 4c %x 4e %x' % (
                    v, [e >> 16 for e in env], step, pq, ps, *c0, *c1, list(vb[0x3c:0x3e]), list(vb[0x3e:0x40]), tbl, out, endp, rst, u4c, u4e))
            if out: break
