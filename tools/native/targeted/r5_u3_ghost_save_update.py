"""Seeds for ghost_save_update (0x800F1930), round 5 U3-pak-save: no session reaches the ghost save screen, so every branch is a seed. A deterministic grid
and a pseudo-random sample of the screen's inputs: the selected row (0..3, with the skipped rows 1 and 2), the slot (0..3), the slot statuses
(-4..2), the held and edge pad words (the four directions, A, B, both), the confirm / notice flags, the confirm answer, the saved flag, a ghost
entry or none; the callee log (pak_ghost_save with the selected slot and discard 0 / 1 returning 0 or 1, results_screen_mode_set(5),
ghost_record_match) is what the original calls in each state, modelled here by control flow. Entry only; the reference records the result."""
import random

TEMPLATE = {'addr': 0x800F1930, 'sym': b'ghost_save_update', 'ret': 'v'}
ROW, SLOT, STAT, CUR, EDGE = 0x80144DA0, 0x801460C0, 0x801461C0, 0x80156944, 0x8015694C
NAME_OPEN, CONFIRM, YES, SAVED, PROFILE, COMP = 0x801460F0, 0x801460FC, 0x80146131, 0x80146148, 0x8014A160, 0x801461A8
SAVE, MODE_SET, MATCH = 0x800CC040, 0x800F1210, 0x800F0F44
PROFILE_V, COMP_V = 0x80146150, 0x8013F1FC


def seeds(D):
    out = []

    def put(w, addr, v, n=4):
        for i in range(n):
            a = addr + i
            b = (v >> (8 * (n - 1 - i))) & 0xFF
            wa = a & ~3
            sh = 24 - 8 * (a & 3)
            w[wa] = (w.get(wa, 0) & ~(0xFF << sh)) | (b << sh)

    def one(row=0, slot=0, st=(0, 0, 0, 0), cur=0, edge=0, confirm=0, yes=0, name_open=0, saved=0, profile=PROFILE_V, comp=COMP_V, rets=(1, 1, 1)):
        st = list(st) + [0] * (10 - len(st))
        w = {}
        put(w, ROW, row & 0xFFFFFFFF)
        put(w, SLOT, slot & 0xFF, 1)
        for i, v in enumerate(st):
            put(w, STAT + 4 * i, v & 0xFFFFFFFF)
        put(w, CUR, cur)
        put(w, EDGE, edge)
        put(w, CONFIRM, confirm, 1)
        put(w, YES, yes, 1)
        put(w, NAME_OPEN, name_open, 1)
        put(w, SAVED, saved, 1)
        put(w, PROFILE, profile)
        put(w, COMP, comp)
        kids = []
        rets = list(rets)

        def skipped(r):
            return r == 1 or (r == 2 and st[slot] != 0 and st[slot] != 1)

        while skipped(row):
            row -= 1
            if row < 0:
                row = 3

        def save(discard):
            kids.append(D.kid(SAVE, [slot, profile, comp, discard], rets.pop(0) if rets else 1))
            return kids[-1]['ret'][0]

        if confirm == 1 and cur & 12288:
            pass
        elif row == 0 and cur & 12288:
            if edge & 4096:
                slot = slot - 1
                if slot < 0:
                    slot = 3
            elif edge & 8192:
                slot = slot + 1
                if slot > 3:
                    slot = 0
        elif edge & 3072:
            if edge & 1024:
                row -= 1
                if row < 0:
                    row = 3
                while skipped(row):
                    row -= 1
                    if row < 0:
                        row = 3
            elif edge & 2048:
                row += 1
                if row > 3:
                    row = 0
                while skipped(row):
                    row += 1
                    if row > 3:
                        row = 0
        elif edge & 3:
            finished = 0
            if name_open == 1:
                pass
            elif confirm == 1:
                if (edge & 2) and yes == 1:
                    save(0)
            elif saved == 1:
                finished = 1
            elif (edge & 2) and row == 2:
                if st[slot] == 0:
                    save(0)
            if row == 3:
                save(1)
                finished = 1
            if finished == 1:
                kids.append(D.kid(MODE_SET, [5]))
        kids.append(D.kid(MATCH, [slot]))
        return {'args': [], 'words': w, 'kids': kids}

    # the grid of one frame's input over every row and slot status
    for row in range(4):
        for status in (0, 1, 2, -1, -4):
            for edge in (0x1000, 0x2000, 0x400, 0x800, 0x1, 0x2, 0x3, 0):
                for cur in (0, 0x1000):
                    out.append(one(row=row, slot=(row + status) & 3, st=(status, 1, 2, 0), cur=cur, edge=edge))
    rnd = random.Random(2049)
    for _ in range(260):
        out.append(one(row=rnd.randrange(4), slot=rnd.randrange(4), st=[rnd.choice((0, 1, 2, -1, -2, -3, -4)) for _ in range(4)],
                       cur=rnd.choice((0, 0x1000, 0x2000, 0x3000, 0x400)), edge=rnd.choice((0, 0x1000, 0x2000, 0x400, 0x800, 0x1, 0x2, 0x3, 0x1400, 0x2800, 0x403, 0x802)),
                       confirm=rnd.choice((0, 1, 1)), yes=rnd.choice((0, 1)), name_open=rnd.choice((0, 1, 0)), saved=rnd.choice((0, 1, 0)),
                       profile=rnd.choice((PROFILE_V, 0)), comp=rnd.choice((COMP_V, 0)), rets=[rnd.choice((0, 1)) for _ in range(2)]))
    return out
