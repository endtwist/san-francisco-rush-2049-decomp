"""Seeds for attract_state_run (0x800FD024): the 6 recorded calls are all steady-state ones (element exists, no abort, no key, deadline not
passed), so the first call (NewMultiBlit, viScheduleTick, the counter wrap), the abort exit, the key / deadline exit with and without the
element and the counter 5 case are targeted. Entry only (seed_cases.py); the callee log follows the code's path with the answers the seed
declares (the descriptor passed to NewMultiBlit is 0x80114128, the handle it returns is 0x80700000)."""
import r2_b4_lib as L

TEMPLATE = {'addr': 0x800FD024, 'sym': b'', 'ret': 'v'}
STARTED, F54, B6994, ABORT, EDGE, STEP, BLIT = 0x8011414C, 0x80114154, 0x80156994, 0x80157244, 0x8015694C, 0x80114158, 0x80114150
H = 0x80700000
D_ = None
NEWMB, VISCHED, DLP, RMBLIT, ADR, CPIC = 0x800B37E8, 0x800014F0, 0x800015BC, 0x800B358C, 0x800FCDF8, 0x800B6138


def one(started, step, abort, f54, edge, dl, blit=0, b6994=1):
    words = {STARTED: started << 24, F54: f54 << 24, B6994: b6994 << 24, ABORT: abort << 24, EDGE: edge, STEP: (step & 0xFFFF) << 16,
             BLIT: blit}
    D = D_
    kids = []
    dls = list(dl)

    def dlk():
        kids.append(D.kid(DLP, [], dls.pop(0) if dls else 0))
        return kids[-1]['ret'][0]
    if not started:
        kids.append(D.kid(NEWMB, [0, 0, 0x80114128, 1], H, []))
        blit = H
        kids.append(L.kid_args(D, VISCHED, [('f', 30.0)]))
        step += 1
        if step >= 6:
            step = 0
        if not b6994 and step >= 5:
            step = 0
        kids.append(D.kid(CPIC, [], 0))
    kids.append(D.kid(ADR, [1], 0))

    def leave():
        if blit:
            kids.append(D.kid(RMBLIT, [blit], 0))
        kids.append(D.kid(ADR, [0], 0))
    if abort and f54:
        leave()
    else:
        go = bool((edge & 7) and f54)
        if not go:
            go = bool(dlk())
        if go:
            leave()
            if step == 5:
                dlk()
    return {'args': [], 'words': words, 'kids': kids}


def seeds(D):
    global D_
    D_ = D
    L.use_sp(0x800FD024)
    out = []
    for started in (0, 1):
        for step in (0, 3, 4, 5):
            for b6994 in (0, 1):
                if started or b6994 or step in (0, 4, 5):
                    out.append(one(started, step, 0, 0, 0, [0], b6994=b6994))
    # the first call at the wrap
    for step in (4, 5, 6):
        for b6994 in (0, 1):
            out.append(one(0, step, 0, 1, 0, [0], b6994=b6994))
    # exits: abort with the flag, abort without it, keys 1, 2, 4, 8 with and without the flag, the deadline, step 5 with and without it
    for blit in (0, H):
        for step in (0, 5):
            out.append(one(1, step, 1, 1, 0, [0], blit=blit))
            out.append(one(1, step, 1, 0, 0, [0], blit=blit))
            out.append(one(1, step, 1, 0, 0, [1, 1], blit=blit))
            for edge in (1, 2, 4, 8, 3, 16):
                for f54 in (0, 1):
                    for dl in ([0], [1, 1], [1, 0]):
                        out.append(one(1, step, 0, f54, edge, dl, blit=blit))
    out.append(one(0, 4, 0, 1, 1, [0]))
    out.append(one(0, 3, 1, 1, 0, [0]))
    return out
