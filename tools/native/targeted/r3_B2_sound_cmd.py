"""Seeds for the loop body of sound_cmd_thread (ROM 0x800992F8, `musyx_sound_cmd_handle`), which no recorded session reaches: the thread
itself never returns, so the harness cannot run it, but the body it runs per received message can be called on its own.

The body is registered as a function of its own in scratch copies of the tree only (`make_trees`, below: it appends a thunk and a
`pp_info_snd_cmd_handle` at 0x800992F8 to audio/sound_cmd_thread.c of the reference tree and of the native tree; nothing of it is committed to
game/). The author states only the entry of each call: the command block (or the retrace message) and the sound lists, the sounds and the events
it reads, with the callee log the opcode is going to make (the ROM-side callees are answered from it: the lock, the voice requests, snd_node_free
...). The reference (the unconverted port) runs each seed and keeps its own record (seed_cases.py); a seed whose callee calls differ from the
declared log is dropped by the harness and the tool says how many were kept. Nothing in a seed is an expectation.

  python3 tools/native/targeted/r3_B2_sound_cmd.py make_trees REF_GAME NATIVE_GAME     (append the test registration; native tree: its thunk makes the node object)
  tools/native/targeted/seed_cases.py --cases DIR --ref-tree REF_GAME --fn 0x800992F8 --spec this.py
"""
import itertools
import struct
import sys

TEMPLATE = {'addr': 0x800992F8, 'sym': b'snd_cmd_handle', 'ret': 'v'}

POOL = 0x80142DD8
NODES = 0x80217118          # the 68-byte sound nodes (snd_sources.table)
EVENTS = 0x80222000         # event records
EVENT_SIZE = 0x3C           # the event pool's record stride (boot_gfx.c EVENT_SIZE)
LOCK, CMDQ = 0x80142728, 0x801427A8
PLAYING, WAITING = 0x80144020, 0x80144C50
PLAYING_HEAD, PLAYING_COUNT, PLAYING_FLAGS = 0x80144028, 0x80144024, 0x80144020
WAIT_HEAD, WAIT_COUNT, WAIT_FLAGS = 0x80144C58, 0x80144C54, 0x80144C50
CUR_SONG, CLOCK, EVENT_HEAD = 0x80110240, 0x80152748, 0x80149868

RECV, SEND = 0x80007270, 0x800075E0
NODE_FREE, REQUEUE = 0x80095800, 0x800959DC
VSTOP, VVOL, VPAN, VSUR, VDOP, VSTART = 0x80095924, 0x80095BFC, 0x80095B10, 0x80095A24, 0x8009570C, 0x80095D04
LIST_REMOVE, LIST_INSERT = 0x8009211C, 0x80091FBC
STOP_ALL, MUSIC_START, MUSIC_STOP, MASTER_VOL, FADE_HANDLE, FRAME_UPDATE = 0x800958B8, 0x800979A0, 0x80096238, 0x80095528, 0x800954A8, 0x80098FB8

KIND_F = 102


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def node_addr(k):
    return NODES + 68 * k


def new_node(k, **kw):
    n = dict(k=k, addr=node_addr(k), next=0, prev=0, owner=PLAYING, state=2, mode=0, paused=0, looped=0, msgc=1, start=0.0, px=0.5, py=0.5, pz=0.0,
             pw=1.0, k34=7, k38=9, handle=0x105)
    n.update(kw)
    return n


def node_words(n):
    a = n['addr']
    return {a: n['next'], a + 4: n['prev'], a + 8: n['owner'], a + 0x10: n['state'], a + 0x14: n['mode'],
            a + 0x18: (n['paused'] & 0xFF) << 24 | (n['looped'] & 0xFF) << 16 | (n['msgc'] & 0xFF) << 8,
            a + 0x20: fb(n['start']), a + 0x24: fb(n['px']), a + 0x28: fb(n['py']), a + 0x2C: fb(n['pz']), a + 0x30: fb(n['pw']),
            a + 0x34: n['k34'], a + 0x38: n['k38'], a + 0x3C: n['handle'] & 0xFFFFFFFF}


def link(nodes):
    for i, n in enumerate(nodes):
        n['next'] = nodes[i + 1]['addr'] if i + 1 < len(nodes) else 0
        n['prev'] = nodes[i - 1]['addr'] if i else 0
    return nodes


def f(x):
    return (KIND_F, fb(x))


def kid(addr, args=(), ret=0):
    ar = []
    for a in args:
        ar.append(a if isinstance(a, tuple) else (105, a & 0xFFFFFFFF))
    return {'addr': addr, 'args': ar, 'ret': (ret & 0xFFFFFFFF, 0, 0, 0), 'chg': [], 'in': []}


def lock(inner):
    return [kid(RECV, [LOCK, 0, 1], 0)] + inner + [kid(SEND, [LOCK, 0, 0], 0)]


def cmd_words(blk, kind, value=0, w8=0, w12=0, w16=0, node=0):
    return {blk: 0xFFFF0000 | (kind & 0xFF) << 8 | 1, blk + 4: value & 0xFFFFFFFF, blk + 8: w8 & 0xFFFFFFFF, blk + 12: w12 & 0xFFFFFFFF,
            blk + 16: w16 & 0xFFFFFFFF, blk + 20: node}


def lists_words(P, W):
    w = {PLAYING_FLAGS: 0x00010000, PLAYING_COUNT: len(P), PLAYING_HEAD: P[0]['addr'] if P else 0,
         WAIT_FLAGS: 0x00010000, WAIT_COUNT: len(W), WAIT_HEAD: W[0]['addr'] if W else 0}
    for n in P + W:
        w.update(node_words(n))
    return w


def seed(blk, words, kids):
    return {'args': [blk], 'words': words, 'kids': kids}


def free(n):
    return kid(NODE_FREE, [n['addr']])


def seeds(D):
    out = []
    blk = POOL + 24 * 3

    # a scheduler retrace message: the s16 at the message is 1
    for msg in (POOL, POOL + 24 * 50):
        out.append(seed(msg, {msg: 0x00010000 | 0x0101}, [kid(FRAME_UPDATE)]))
    out.append(seed(blk, {blk: 0x00010000, blk + 4: 5}, [kid(FRAME_UPDATE)]))

    # opcodes 0, 1: the song
    for cur, value, b8 in itertools.product((0xFFFFFFFF, 3, 7), (7, 0xFFFFFFFF), (0, 0x7F, 0x80, 0xFF)):
        words = cmd_words(blk, 0, value, w8=b8 << 24)
        words[CUR_SONG] = cur
        started = not (cur == value or cur < 0x80000000)
        out.append(seed(blk, words, lock([kid(MUSIC_START, [value, (b8 - 256) if b8 >= 128 else b8])] if started else [])))
    for cur in (0xFFFFFFFF, 0, 5, 0x80000000):
        words = cmd_words(blk, 1)
        words[CUR_SONG] = cur
        out.append(seed(blk, words, lock([kid(MUSIC_STOP)] if cur < 0x80000000 else [])))

    # opcode 2: start a sound
    for nstate, mode, f16, m_in in itertools.product((0, 1, 2, 3), (0, 1, 2), (-2.0, 0.5), ('none', 'play', 'wait')):
        n = new_node(10, state=nstate, owner=WAITING, msgc=2, mode=4)
        P, W = [], []
        if m_in == 'play':
            P = link([new_node(11, state=2, mode=4), new_node(12, state=1, mode=4)])
        elif m_in == 'wait':
            W = link([new_node(11, state=0, owner=WAITING, mode=4), new_node(12, state=1, owner=WAITING, mode=4)])
        W = link(W + [n]) if m_in != 'wait' else link(W + [n])
        words = lists_words(P, W)
        words.update(cmd_words(blk, 2, mode, w8=fb(0.25), w12=fb(0.75), w16=fb(f16), node=n['addr']))
        kids = []
        if nstate == 0:
            kids = [free(n)]
        else:
            match = None
            for c in P:
                if c is not n and c['state'] != 0 and c['k34'] == n['k34'] and c['k38'] == n['k38'] and c['mode'] == n['mode']:
                    match = c
                    break
            if mode and match is None:
                for c in W:
                    if c is not n and c['state'] == 1 and c['k34'] == n['k34'] and c['k38'] == n['k38'] and c['mode'] == n['mode']:
                        match = c
                        break
            if mode and match is not None:
                if match['state'] in (1, 2):
                    if mode == 2:
                        kids = [free(n)]
                        out.append(seed(blk, words, lock(kids)))
                        continue
                    if match['state'] == 2:
                        kids.append(kid(VSTOP, [match['handle']]))
                kids.append(free(match))
        out.append(seed(blk, words, lock(kids)))
    # keys that differ in one field: no match
    for field in ('k34', 'k38', 'mode'):
        n = new_node(10, state=2, owner=WAITING, msgc=1, mode=4)
        other = new_node(11, state=2, mode=4)
        other[field] += 1
        words = lists_words([other], link([n]))
        words.update(cmd_words(blk, 2, 1, w8=fb(0.25), w12=fb(0.75), w16=fb(-2.0), node=n['addr']))
        out.append(seed(blk, words, lock([])))
    # the node itself is on the playing list (node != obj test)
    n = new_node(10, state=2, owner=PLAYING, msgc=1, mode=4)
    words = lists_words(link([n]), [])
    words.update(cmd_words(blk, 2, 1, w8=fb(0.25), w12=fb(0.75), w16=fb(0.5), node=n['addr']))
    out.append(seed(blk, words, lock([])))

    # opcode 3: start the voice of a sound
    for nstate, handle, pz, pw, ph in itertools.product((0, 2), (0xFFFFFFFF, 0, 5), (0.0, 0.5), (1.0, 0.7), (0, 1)):
        n = new_node(10, state=nstate, owner=WAITING, msgc=2, pz=pz, pw=pw)
        P = link([new_node(11)]) if ph else []
        words = lists_words(P, link([n]))
        words.update(cmd_words(blk, 3, n['addr']))
        if nstate == 0:
            kids = [free(n)]
        else:
            kids = [kid(VSTART, [n['k34'], f(n['px']), f(n['py'])], handle)]
            if handle != 0xFFFFFFFF:
                kids += [kid(LIST_REMOVE, [WAITING, n['addr']]), kid(LIST_INSERT, [PLAYING, n['addr'], P[0]['addr'] if P else 0])]
                if pz != 0.0:
                    kids.append(kid(VSUR, [handle, f(pz)]))
                if pw != 1.0:
                    kids.append(kid(VDOP, [handle, f(pw)]))
        words[CLOCK] = fb(123.5)
        out.append(seed(blk, words, lock(kids)))

    # opcode 4: update the parameters
    UN = -2.0
    for nstate, paused, vals in itertools.product((0, 1, 2), (0, 1), itertools.product((UN, 0.25), repeat=4)):
        n = new_node(10, state=nstate, msgc=1, paused=paused)
        words = lists_words([n], [])
        words.update(cmd_words(blk, 4, fb(vals[0]), w8=fb(vals[1]), w12=fb(vals[2]), w16=fb(vals[3]), node=n['addr']))
        kids = []
        if nstate == 0:
            kids = [free(n)]
        else:
            if vals[0] != UN and nstate == 2:
                kids.append(kid(VVOL, [n['handle'], f(vals[0])]))
            if vals[1] != UN and nstate == 2:
                kids.append(kid(VPAN, [n['handle'], fb(vals[1])]))
            if vals[2] != UN and nstate == 2:
                kids.append(kid(VSUR, [n['handle'], f(vals[2])]))
            if vals[3] != UN and nstate == 2 and paused == 0:
                kids.append(kid(VDOP, [n['handle'], f(vals[3])]))
        out.append(seed(blk, words, lock(kids)))

    # opcodes 5, 6: stop and free a sound
    for op, nstate, looped, handle in itertools.product((5, 6), (0, 1, 2, 3), (0, 1), (0x105, 0xFFFFFFFF)):
        n = new_node(10, state=nstate, looped=looped, msgc=3, handle=handle)
        words = lists_words([n], [])
        words.update(cmd_words(blk, op, n['addr']))
        if nstate == 0:
            kids = [free(n)]
        elif op == 5:
            kids = [kid(VSTOP, [handle]), kid(REQUEUE if looped else NODE_FREE, [n['addr']])]
        else:
            kids = ([kid(VSTOP, [handle])] if nstate == 2 else []) + [free(n)]
        out.append(seed(blk, words, lock(kids)))

    # opcode 7: stop everything
    for ne, npl, nwt in itertools.product((0, 1, 3), (0, 1, 3), (0, 2)):
        ev = []
        for i in range(ne):
            a = EVENTS + EVENT_SIZE * i          # the pool's slots (boot_gfx.c: EVENT_COUNT records of EVENT_SIZE bytes in one block)
            ev.append(a)
        P = link([new_node(11 + i, state=2) for i in range(npl)])
        W = link([new_node(20 + i, state=1, owner=WAITING) for i in range(nwt)])
        words = lists_words(P, W)
        words[EVENT_HEAD] = ev[0] if ev else 0
        for i, a in enumerate(ev):
            words[a] = ev[i + 1] if i + 1 < len(ev) else 0
            words[a + 0xC] = 0x01010000 if i % 2 else 0x00010000
        words.update(cmd_words(blk, 7))
        kids = [kid(STOP_ALL)] + [free(n) for n in P] + [free(n) for n in W]
        out.append(seed(blk, words, lock(kids)))

    # opcodes 8, 9: pause and resume
    for op, states, paused, nw in itertools.product((8, 9), itertools.product((1, 2), repeat=2), itertools.product((0, 1), repeat=2), (0, 2)):
        P = link([new_node(11 + i, state=states[i], paused=paused[i], pw=0.6 + 0.1 * i) for i in range(2)])
        W = link([new_node(20 + i, state=1, owner=WAITING, paused=i) for i in range(nw)])
        words = lists_words(P, W)
        words.update(cmd_words(blk, op))
        kids = []
        for n in P:
            if op == 8 and n['state'] == 2:
                kids.append(kid(VDOP, [n['handle'], f(0.0)]))
            if op == 9 and n['paused'] != 0 and n['state'] == 2:
                kids.append(kid(VDOP, [n['handle'], f(n['pw'])]))
        out.append(seed(blk, words, lock(kids)))

    # opcode 10: master volume (float, float * 1000, two signed bytes); opcode 11: the fade command byte
    for v, ms, b0c, b0d in itertools.product((0.0, 0.5, 1.0), (0.0, 0.25, 2.5), (0, 1, 0x7F, 0x80, 0xFF), (0, 1, 0x80)):
        words = cmd_words(blk, 10, fb(v), w8=fb(ms), w12=(b0c << 24) | (b0d << 16))
        sb = lambda b: b - 256 if b >= 128 else b
        out.append(seed(blk, words, lock([{'addr': MASTER_VOL, 'args': [f(v), (105, int(ms * 1000.0) & 0xFFFFFFFF), (105, sb(b0c) & 0xFFFFFFFF), (105, sb(b0d) & 0xFFFFFFFF)],
                                           'ret': (0, 0, 0, 0), 'chg': [], 'in': []}])))
    for b in (0, 1, 2, 0x7F, 0x80, 0xFF):
        words = cmd_words(blk, 11, b << 24)
        out.append(seed(blk, words, lock([kid(FADE_HANDLE, [(b - 256) if b >= 128 else b])])))
    # opcodes with nothing to do
    for op in (12, 13, 200, 255):
        out.append(seed(blk, cmd_words(blk, op), lock([])))
    return out


APPEND_REF = '''
/* r3-B2 test registration (scratch trees only): the loop body of the thread as a function of its own */
static PPRet pp_thunk_snd_cmd_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    musyx_sound_cmd_handle(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_handle = { "snd_cmd_handle", 0x800992F8u, "i", 'v', 32, pp_thunk_snd_cmd_handle, 'g' };
'''

# the native tree: the sound node a command block names is a pointer member of a global array, which the state import leaves as a token
# (it only makes objects behind the pointer members of heap objects): the thunk makes the node object, as voice_req_find's thunk does for the
# request list's tail. Thunk-side glue; it goes with the switch to native state.
APPEND_NATIVE = '''
/* r3-B2 test registration (scratch trees only): the loop body of the thread as a function of its own */
static PPRet pp_thunk_snd_cmd_handle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    if ((s16)(nat_peek_u32(a[0].v.i) >> 16) != 1) {
        SndCmdSlot *cmd = (SndCmdSlot *)nat_map_host(a[0].v.i);

        if (cmd->node != NULL && nat_obj_n64(cmd->node) == 0)
            cmd->node = (SndNode *)nat_obj_at(NAT_SID_heap_800992AC_5440, nat_map_n64(cmd->node));
    }
    musyx_sound_cmd_handle(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_handle = { "snd_cmd_handle", 0x800992F8u, "i", 'v', 32, pp_thunk_snd_cmd_handle, 'g' };
'''


def make_trees(ref, native):
    for g, add in ((ref, APPEND_REF), (native, APPEND_NATIVE)):
        p = g.rstrip('/') + '/audio/sound_cmd_thread.c'
        s = open(p).read()
        if 'pp_info_snd_cmd_handle' not in s:
            # the harness finds the source of an address by a `ROM:` line of the file header
            s = s.replace(' * ROM: 0x800992AC (2180 bytes)\n', ' * ROM: 0x800992AC (2180 bytes)\n * ROM: 0x800992F8 (loop body, test registration)\n', 1)
            open(p, 'w').write(s + add)
        print('registered snd_cmd_handle in', p)


if __name__ == '__main__':
    if len(sys.argv) == 4 and sys.argv[1] == 'make_trees':
        make_trees(sys.argv[2], sys.argv[3])
