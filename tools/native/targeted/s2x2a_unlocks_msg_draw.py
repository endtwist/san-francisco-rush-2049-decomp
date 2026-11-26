"""Seeds for unlocks_msg_draw (0x80103D28), the "new unlocks" message of the post-race screen (results_screen_mode 1), which no recorded session
shows (no session earns an unlock). The state is the circuit session's own post-race screen: every word of its reference image at frame 14622
(pt_circuit, results screen: fonts, language tables, name tables, boxes), with the player's new_flag set and the unlock flags of the items the
seed earns set in unlock_* while the snapshot old_unlock_* keeps the image's flags (an item is new when its flag is set now and was clear
before, as unlocks_msg_update records them). The results box of the player is closed (handle 0), as before the message box opens.
Entry only; the reference records the result (seed_cases.py).

Regenerate (the cases derive from the ROM and stay out of git). REF is the reference export that `tools/native/diffcheck --perturb`
makes (<DC_BUILD>/ref-<rev>/game); DC_CASES the recorded sessions (default /tmp/native-merge3/cases); DC_SESSION_IMAGES the session
reference images (default /private/tmp/native-run-model/dumps, model_pointer_check.py --make-images). DC_SESSION_IMAGES must hold pt_circuit/f_014622_02000000.rdram.gz; the default 5 s limit drops the large seeds.
    DC_CASES=... DC_BUILD=... GC_BUILD_DIR=... RUSH_RESOURCES=Rush2049-Mac/Resources python3 tools/native/targeted/seed_cases.py -t 30 \
        --cases OUT --ref-tree REF --dc-tree game --tree game --fn unlocks_msg_draw --spec tools/native/targeted/s2x2a_unlocks_msg_draw.py --build BUILD
writes OUT/targeted/80103D28.dcc; diffcheck reads it once OUT/targeted is linked into DC_CASES."""
import gzip
import struct
import s2x2a_lib as L

TEMPLATE = {'addr': 0x80103D28, 'sym': b'game/frontend/fe10_ptu.c', 'ret': 'v', 'sp': 0x8081A000}

IMAGE = L.IMAGES + '/pt_circuit/f_014622_02000000.rdram.gz'
NEW_FLAG = 0x80142694
RESULTS_BOXES = 0x80149418
GROUPS = {      # name: (now, before, stride, count)
    'tracks': (0x80150DD8, 0x801426A0, 19, 19),
    'cars': (0x80150E30, 0x801426F0, 13, 13),
    'circuits': (0x80150E88, 0x80142750, 4, 4),
    'trans': (0x80150EB8, 0x80142780, 8, 8),
    'engines': (0x80150ED8, 0x80142AD8, 9, 9),
    'tires': (0x80150F00, 0x80142D78, 5, 5),
    'frames': (0x80150F40, 0x80142DC0, 6, 6),
}
EARN = (        # the items each seed earns: group -> indices
    {},
    {'tracks': [6]},
    {'cars': [6, 7], 'circuits': [1]},
    {'trans': [2], 'engines': [3], 'tires': [1], 'frames': [4]},
)


def seeds(D):
    data = gzip.open(IMAGE).read()
    words = struct.unpack('>%dI' % (len(data) // 4), data)
    base = {0x80000000 + 4 * i: v for i, v in enumerate(words) if v}
    out = []
    for earn in EARN:
        w = dict(base)
        L.setb(w, NEW_FLAG, 1)
        w[RESULTS_BOXES] = 0
        for g, (now, before, stride, count) in GROUPS.items():
            for i in range(count):
                L.setb(w, before + i, L.getb(w, now + i))
            for i in earn.get(g, []):
                L.setb(w, now + i, 1)
                L.setb(w, before + i, 0)
        out.append({'args': [], 'words': w})
    return out
