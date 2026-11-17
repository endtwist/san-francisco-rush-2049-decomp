# gen_cases_fe10_cheats.py — cases of the CHEATS screen handler 0x8039C910
# (game/frontend/fe10_cheats.c); exec'd by gen_cases_fe10.py with its
# globals (case, d, out).
#
# Base states: the load10 emulator dumps (dumps/load10/emu): menu.bin.gz (main
# menu, CHEATS screen never set up: 0x803B308C = 0, all cheat items locked) and
# c06_cheat.bin.gz / v04_cheat.bin.gz (main menu just after leaving the CHEATS
# screen: cursor 14 / 15, items unlocked, the code matcher's record / timer /
# step mid-code). The handler does not test the game state: the screen is
# made current by the pokes (set up 0x803B308C, cursor, unlock bytes, pad).
# The menu sound 0x80092360 is stubbed in every case (it waits on a message
# queue: eret in mipsi), its arguments logged. The screen-sound stop 0x800B358C is stubbed (args logged) where a fake handle
# is poked; the code matcher 0x8038F648 runs as ROM code except where its
# answer is forced (stub, logged).
CH = 0x8039C910
MENU = '${DUMPS}/load10/emu/menu.bin.gz'
C06 = '${DUMPS}/load10/emu/c06_cheat.bin.gz'
V04 = '${DUMPS}/load10/emu/v04_cheat.bin.gz'
PAD, REP, LINK = 0x8015694C, 0x80149784, 0x80157244
SETUP, SND, CUR, EXITQ = 0x803B308C, 0x803B3090, 0x803B3094, 0x803B3098
FLAG = 0x8011648C
VAL = lambda k: 0x801164A4 + 2 * k
BYTE = {0: 0x8017A4D8, 1: 0x8013FECC, 2: 0x8013FECD, 4: 0x801403D0, 5: 0x801427A1, 6: 0x80142B00, 7: 0x80140418,
        8: 0x8014061A, 9: 0x8013F2FC, 10: 0x80142DB0, 11: 0x80143F1C, 12: 0x8017A634, 17: 0x801407B0, 18: 0x801613AB,
        19: 0x801407D0, 20: 0x801427A0}
STOP = ['800B358C/1', '800B5570/1']


def cc(dump, pokes=None, stubs=None, note=''):
    # the menu sound 0x80092360 (also reached from 0x800B5F88) waits on a message queue
    # (osRecvMesg: eret in mipsi): stubbed on both sides in every case, its 4 args logged
    case('cheats', 'fx:track', pokes=pokes, stubs=['80092360/4'] + (stubs or []), note=note)
    out[-1] = out[-1].replace(d('fx:track'), dump, 1)


def up(*pk, cur=0, pad=0, rep=0, unl=None):
    """CHEATS screen already set up, cursor cur, pad edge / repeat words, unlock byte of cur"""
    q = [(SETUP, 1, 1), (CUR, 4, cur), (PAD, 4, pad), (REP, 4, rep), (LINK, 1, 0), (EXITQ, 4, 0)]
    if unl is not None:
        q.append((FLAG + cur, 1, unl))
    return q + list(pk)


# ---- as captured / set-up ---------------------------------------------------------------------
for dump in (MENU, C06, V04):
    cc(dump, note='as captured (set-up runs)')
    cc(dump, pokes=up(), note='set up, idle')
# set-up: every cheat byte at distinct values (0x801427A0 at its wrap edges; 0x80142DB0 2 / other)
SRCV = [(BYTE[k], 1, 0x30 + k) for k in BYTE if k not in (10, 20)]
for b20 in (0, 8, 9, 0x13, -1, 0x7F, -0x80):
    for b10 in (0, 2, 1, 0x82):
        cc(MENU, pokes=SRCV + [(BYTE[20], 1, b20), (BYTE[10], 1, b10), (VAL(3), 2, 0x5A5A), (VAL(13), 2, 0x1234)],
           note='set-up 27A0 %d 2DB0 %d' % (b20, b10))
# set-up with a stale cursor / matcher state (the set-up resets them)
cc(C06, pokes=[(CUR, 4, 7), (EXITQ, 4, 3), (0x803B4280, 4, 5), (SND, 4, 0x1234)], note='set-up over stale cursor / exit / step')
# set-up + an edge in the same frame
for pad in (1, 4, 0x1000, 0x2000):
    cc(MENU, pokes=[(PAD, 4, pad), (FLAG, 1, 1)], stubs=STOP, note='set-up + edge %X' % pad)

# ---- A / START: exit request, B and other bits ignored ---------------------------------------
for pad in (1, 2, 4, 5, 8, 0x10, 0x3001, 0xFFFFFFFF):
    for dump in (MENU, C06):
        cc(dump, pokes=up(pad=pad, rep=0x400), stubs=STOP, note='edge %X' % pad)
cc(MENU, pokes=up(pad=1), note='A, sound 0, callees as ROM')
for snd in (0, 0x8004):
    cc(MENU, pokes=up((SND, 4, snd), pad=4), stubs=STOP, note='START sound %X' % snd)
    cc(MENU, pokes=up((SND, 4, snd), (LINK, 1, 1)), stubs=STOP, note='link flag sound %X' % snd)
    cc(MENU, pokes=up((SND, 4, snd), (LINK, 1, 1), (EXITQ, 4, 2)), stubs=STOP, note='link flag + exit request sound %X' % snd)
    cc(MENU, pokes=up((SND, 4, snd), (EXITQ, 4, 7)), stubs=STOP, note='stale exit request sound %X' % snd)
cc(MENU, pokes=up((LINK, 1, 0x80)), stubs=STOP, note='link flag 0x80')

# ---- up / down (repeat word) -------------------------------------------------------------------
for rep in (0x400, 0x800, 0xC00, 0x200, 0x1000, 0x3FF, 0xFFFFF3FF):
    for cur in (0, 1, 10, 19, 20, 21, 22, -1, -2):
        cc(C06, pokes=up(cur=cur, rep=rep), note='rep %X cursor %d' % (rep & 0xFFFFFFFF, cur))
for cur in range(21):
    cc(MENU, pokes=up(cur=cur, rep=0x800, unl=1), note='down from %d' % cur)

# ---- left / right on every item ----------------------------------------------------------------
EDGEV = {10: (0, 2, 1, -1), 11: (0, 1, 2, 3, -1), 12: (0, 2, 3, -2), 18: (0, 3, 4, -1, 2), 20: (0, 1, 8, 0x12, 0x13, 0x14, 0x1A, 0x1B, 0x7F, -1)}
for k in range(21):
    for pad in (0x1000, 0x2000, 0x3000):
        vals = EDGEV.get(k, (0, 1, -2) if k in BYTE else (0,))
        for v in vals:
            pk = [(BYTE[k], 1, v)] if k in BYTE else [(VAL(k), 2, (0x5A5B, 0)[pad == 0x2000])]
            cc(C06, pokes=up(*pk, (VAL(k), 2, 0x7777) if k in BYTE else (VAL(20), 2, 0x7777), cur=k, pad=pad, unl=1),
               stubs=['800B5F88/1'], note='item %d pad %X value %d' % (k, pad, v))
# items 3 / 13..16 flipping each way
for k in (3, 13, 14, 15, 16):
    for v in (0, 1, -1):
        cc(MENU, pokes=up((VAL(k), 2, v), cur=k, pad=0x2000, unl=0x80), note='table item %d %d' % (k, v))
# the call itself as ROM code (menu_input_sound_leftright) and the edge passed
cc(C06, pokes=up(cur=14, pad=0x2000, unl=1), note='right on 14, 0x800B5F88 as ROM')
cc(C06, pokes=up(cur=20, pad=0x1004 & ~4, unl=1), note='left on 20, 0x800B5F88 as ROM')
# locked item: no change, the matcher runs
for k in (0, 14, 15, 20):
    cc(C06, pokes=up(cur=k, pad=0x2000, unl=0), note='right on locked %d' % k)
# cursor out of range with the edge (index past the table: the unsigned guard)
for cur in (21, 22, -1):
    cc(MENU, pokes=up(cur=cur, pad=0x2000, unl=1), stubs=['800B5F88/1'], note='right cursor %d out of range' % cur)
# up/down then left/right in the same frame: the new cursor's item
for rep, cur in ((0x400, 0), (0x800, 20), (0x400, 15), (0x800, 13)):
    nc = (cur - 1) % 21 if rep == 0x400 else (cur + 1) % 21
    cc(C06, pokes=up((FLAG + nc, 1, 1), cur=cur, pad=0x2000, rep=rep), stubs=['800B5F88/1'], note='rep %X from %d + right' % (rep, cur))

# ---- the code matcher's answer ------------------------------------------------------------------
for v0 in (0, 1, 0x101, 0xFF):
    for cur in (0, 15, 20):
        cc(MENU, pokes=up(cur=cur, unl=0), stubs=['8038F648:%X/0' % v0], note='matcher answers %X cursor %d' % (v0, cur))
cc(MENU, pokes=up(cur=5, unl=0, rep=0x800), stubs=['8038F648:1/0'], note='matcher on the new cursor')
# matcher as ROM code mid-code (c06: record 14, step 13 of 13): the last press completes it
for pad, held in ((0x80, 0x3C300), (0x80, 0), (0x100, 0x3C300), (0, 0x3C300)):
    cc(C06, pokes=up((0x80156944, 4, held), (0x803B4278, 4, 0x803B3460 + 0xA4 * 14), (0x803B4280, 4, 12), (0x803B427C, 4, 0x4E6E6B28), cur=14, pad=pad, unl=0),
       note='matcher ROM pad %X held %X' % (pad, held))

# ---- designed against the mutation survivors ----------------------------------------------------
# set-up over a stale matcher step with item 0 unlocked (the matcher does not run and reset it)
cc(C06, pokes=[(FLAG, 1, 1), (0x803B4280, 4, 5), (0x803B427C, 4, 0x4E6E6B28)], note='set-up over stale step, item 0 unlocked')
# repeat-word neighbour bits of the up test
for rep in (0x801, 0x802, 0xA00):
    cc(C06, pokes=up(cur=5, rep=rep), note='rep %X' % rep)
# A with left / right in the same frame (the edge test continues after the exit request): d from bit 0x1000 only
for pad in (0x2001, 0x1001, 0x2004):
    for k, v in ((11, 1), (12, 1), (18, 2), (20, 0x14)):
        cc(C06, pokes=up((BYTE[k], 1, v), cur=k, pad=pad, unl=1), stubs=STOP, note='edge %X on item %d' % (pad, k))
