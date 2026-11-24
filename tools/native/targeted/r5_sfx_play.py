"""Seeds for sfx_play (0x800B61A8), which no recorded session calls. THE FORWARDING PATH IS NOT SEEDED: when sound is enabled and the id is not -1 the function calls snd_play, which takes a node from the
sound node free list, moves it to the wait list and posts a command; the harness runs that callee for real, and the node lists are heap objects that words alone cannot give the native state (the import makes
objects for the list head and tail only, the owner and link pointers of the nodes stay tokens): with the lists set up as words snd_play crashes (a null node) or leaves the lists unchanged
(seeded as in this file's earlier form; the round 3 spec of snd_node_alloc itself fails 216 of 216 cases for the same reason). The seeds here are the cases that return -1 without a call (sound disabled, or id -1);
Cases: the sfx_enable byte (the top byte of the word at 0x8010FFC0) at 0, 1, 0x80, 0xFF and with only its lower bytes set, the sound id at -1
and at ids inside the 228-entry looped-flag table of snd_play (0, 1, 2, 37, 100, 226, 227: with sound enabled they would be forwarded, see above), the other three arguments over small,
large and negative values. The state words (free list, wait list, handle words, command pool) are in the seeds as they were written for the forwarding path. Entry only; the reference records the
result (seed_cases.py)."""
import struct
import r5_u11_lib as L

TEMPLATE = {'addr': 0x800B61A8, 'sym': b'game/audio/sfx_play.c', 'ret': 'i', 'sp': 0x8081A000}

ENABLE = 0x8010FFC0
RECV, SEND = 0x80007270, 0x800075E0
LOCK, CMDQ = 0x80142728, 0x801427A8
POOL = 0x80142DD8
FREE, WAIT, WAIT_HEAD = 0x80143FF8, 0x80144C50, 0x80144C58
SHIFT, MASK, SERIAL = 0x801460F8, 0x80146104, 0x80110254
FLAGS = 0x8011F5CC
NODES = 0x80310000


def node(k):
    return NODES + 68 * k


def state(nfree, nwait, shift, mask, serial, k_free, sid, flagbyte):
    w = {}
    w[FREE] = 0x00010000
    w[FREE + 4] = nfree
    w[FREE + 8] = node(0)
    w[FREE + 12] = node(nfree - 1)
    for k in range(nfree):
        w[node(k) + 0] = node(k + 1) if k + 1 < nfree else 0
        w[node(k) + 4] = node(k - 1) if k else 0
        w[node(k) + 8] = FREE
        w[node(k) + 12] = 0x00000A00 + k * 0x1111
        w[node(k) + 32] = L.fbits(7.0)
        w[node(k) + 36] = L.fbits(1.0)
        w[node(k) + 40] = L.fbits(2.0)
        w[node(k) + 44] = L.fbits(3.0)
        w[node(k) + 48] = L.fbits(4.0)
        w[node(k) + 64] = 0x80320000
    w[WAIT] = 0x00010000
    w[WAIT + 4] = nwait
    w[WAIT_HEAD] = node(10) if nwait else 0
    w[WAIT + 12] = node(10 + nwait - 1) if nwait else 0
    for k in range(nwait):
        w[node(10 + k) + 0] = node(10 + k + 1) if k + 1 < nwait else 0
        w[node(10 + k) + 4] = node(10 + k - 1) if k else 0
        w[node(10 + k) + 8] = WAIT
    w[SHIFT], w[MASK], w[SERIAL] = shift, mask, serial
    for k in range(128):
        used = 1 if k < k_free else (0 if k == k_free else (1, 0)[k % 2])
        w[POOL + 24 * k] = (0x1000 + k) << 16 | used
    L.put(w, FLAGS + sid, 1, flagbyte)
    return w


def seeds(D):
    out = []
    n = 0
    for en in (0x00000000, 0x01000000, 0x80000000, 0xFF000000, 0x00FFFFFF, 0x00010000, 0x7F000000, 0x01FFFFFF):
        for sid in (-1, 0, 1, 2, 37, 100, 226, 227):
            for a1, a2, a3 in ((0, 0, 0), (1, 1, 1), (-1, 5, 255), (0x7FFFFFFF, -0x80000000, 128), (100, 0x10000, 7)):
                n += 1
                sidw = sid & 0xFFFFFFFF
                calls = (en >> 24) != 0 and sidw != 0xFFFFFFFF
                idx = sid if sid >= 0 else 0
                nfree = (1, 2)[n % 2]
                nwait = (0, 1)[(n // 2) % 2]
                shift, mask = ((4, 0xF), (0, 0xFF), (8, 0xFF))[n % 3]
                limit = (~mask & 0xFFFFFFFF) >> ((shift + 1) & 31)
                serial = (1, 3, limit - 1, limit, limit + 1)[(n // 3) % 5] & 0xFFFFFFFF
                k_free = (0, 0, 5, 127)[n % 4]
                w = state(nfree, nwait, shift, mask, serial, k_free, idx, (0, 1, 0xFF, 0x80)[n % 4])
                w[ENABLE] = en
                if calls:
                    continue            # the forwarding path (see the docstring) is not seeded
                out.append({'args': [sid, a1, a2, a3], 'words': w})
    return out
