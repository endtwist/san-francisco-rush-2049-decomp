"""Seeds for ghost_save_draw (0x80104B14), the SAVE GHOST screen of the post-race flow (results_screen_mode 4). No recorded session shows it:
results_screen_step enters mode 4 after a ghost race only when unlocks.all_unlocked is set; otherwise it saves the ghost at once and goes to
mode 5, which is what the pak_ghost and pt_ghost sessions do.

The state is the pak_ghost session's own results screen: every word of its reference image at field 14970 (after the ghost race with a Controller
Pak, results_screen_mode 5: fonts, language tables, port names, players). On top of it each seed puts what results_screen_step and
pak_ghost_compress have made when mode 4 starts:
  - ghost.compressed = the pak entry slot pak_entry_alloc hands out first (pak_entry_slots[0], bound to pak_entries[0]); the entry holds the
    track, mode, name and ident of the ghost header and its time (score), as pak_ghost_compress copies them; the name is the player's
    profile name in the image ("PLAYER 1"); ghost.save_port = 0, the port of the pak;
  - the screen's own state as ghost_save_update leaves it between frames: the selected row ghost_save_row, the port's status
    ghost_port_status[0] (-5..-1 the pak states, 0 no ghost of the track, 1 / 2 a saved ghost of the track, slower / faster), and at most one
    of the three dialogs (notice_name_open, confirm_open with confirm_yes, notice_port_open);
  - with status 1 or 2 (and for the name notice) the port's saved ghost: pak_port_slots[0].slot = pak_entry_slots[1], bound to pak_entries[1]
    (the ghost of this track already on the pak, its own name and time), as pak_note_scan binds the notes of a pak.
Entry only; the reference records the result (seed_cases.py).

Regenerate (the cases derive from the ROM and stay out of git). REF is the reference export that `tools/native/diffcheck --perturb`
makes (<DC_BUILD>/ref-<rev>/game); DC_CASES the recorded sessions (default /tmp/native-merge3/cases); DC_SESSION_IMAGES the session
reference images (default /private/tmp/native-run-model/dumps, model_pointer_check.py --make-images). DC_SESSION_IMAGES must hold the pak_ghost session images.
    for i in 0 4 8 12 16; do SEED_INDEX=$i DC_CASES=... DC_BUILD=... GC_BUILD_DIR=... RUSH_RESOURCES=Rush2049-Mac/Resources \
        python3 tools/native/targeted/seed_cases.py -t 30 --entry seeds_part $( [ $i -gt 0 ] && echo --merge ) --cases OUT --ref-tree REF \
        --dc-tree game --tree game --fn ghost_save_draw --spec tools/native/targeted/s2x2a_ghost_save_draw.py --build BUILD; done
(four seeds per run: see seeds_part) writes OUT/targeted/80104B14.dcc; diffcheck reads it once OUT/targeted is linked into DC_CASES."""
import gzip
import struct
import s2x2a_lib as L

TEMPLATE = {'addr': 0x80104B14, 'sym': b'game/frontend/fe10_ptu.c', 'ret': 'v', 'sp': 0x8081A000}

IMAGE = L.IMAGES + '/pak_ghost/f_014970_02000000.rdram.gz'
GHOST = 0x801460C0              # ghost_t: save_port byte 0, compressed word at +0xE8
GHOST_COMPRESSED = GHOST + 0xE8
GHOST_SAVE = 0x801460F0         # ghost_save_t: notice_name_open +0, confirm_open +12, confirm_yes +65, notice_port_open +88
GHOST_SAVE_ROW = 0x80144DA0
PORT_STATUS = 0x801461C0        # s32 per port
PORT_SLOTS = 0x80146198         # PakPortSlot per port
ENTRY_SLOTS = 0x8013F1F8        # PakEntrySlot[64]
ENTRIES = 0x8013F390            # PakEntry[64], 44 bytes: track +8, hhigh +9, name +10 (13), ident +24 / +28, score +32
TRACK = 3


def entry(w, k, name, score):
    slot = ENTRY_SLOTS + 4 * k
    e = ENTRIES + 44 * k
    w[slot] = e
    for o in range(0, 44, 4):
        w[e + o] = 0
    L.setb(w, e + 8, TRACK)
    nb = name.encode() + b'\0' * (13 - len(name))
    for i, c in enumerate(nb):
        L.setb(w, e + 10 + i, c)
    w[e + 24] = 0x50314C59
    w[e + 28] = 0x00000001
    w[e + 32] = struct.unpack('>I', struct.pack('>f', score))[0]
    return slot


def seeds(D):
    data = gzip.open(IMAGE).read()
    words = struct.unpack('>%dI' % (len(data) // 4), data)
    base = {0x80000000 + 4 * i: v for i, v in enumerate(words) if v}
    out = []

    def one(status, row, dialog=None, yes=0, saved=False):
        w = dict(base)
        w[GHOST_COMPRESSED] = entry(w, 0, 'PLAYER 1', 83.417)
        L.setb(w, GHOST, 0)
        w[PORT_STATUS] = status & 0xFFFFFFFF
        w[GHOST_SAVE_ROW] = row
        for off in (0, 12, 65, 88):
            L.setb(w, GHOST_SAVE + off, 0)
        if dialog is not None:
            L.setb(w, GHOST_SAVE + {'name': 0, 'confirm': 12, 'port': 88}[dialog], 1)
            L.setb(w, GHOST_SAVE + 65, yes)
        w[PORT_SLOTS] = entry(w, 1, 'PLAYER 1', 91.250 if status == 1 else 79.875) if saved else 0
        out.append({'args': [], 'words': w})

    for status in (-5, -4, -3, -2, -1, 0):
        one(status, status + 5 if status < -1 else 0)
    for status in (1, 2):
        for row in (0, 1, 2, 3):
            one(status, row, saved=True)
    one(0, 1, 'confirm', 0)
    one(0, 1, 'confirm', 1)
    one(1, 1, 'name', 0, saved=True)
    one(0, 0, 'port')
    return out


def seeds_part(D):
    """SEED_COUNT seeds from SEED_INDEX on (default 4 from 0). Each seed holds a whole session image: one reference run of more than four of them
    outlasts the harness run and the rest come back as "no run", so the seeds are made four at a time (see the command above)."""
    import os
    i = int(os.environ.get('SEED_INDEX', '0'))
    return seeds(D)[i:i + int(os.environ.get('SEED_COUNT', '4'))]
