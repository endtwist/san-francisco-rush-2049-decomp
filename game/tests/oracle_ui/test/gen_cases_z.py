#!/usr/bin/env python3
"""game/tests/oracle_ui/test/gen_cases_z.py -- cleanup lane Z (docs/128): designed lines for
track_render_process 0x800A377C, the per-controller Controller Pak poll.

Base states: the real entry captures of the pak sessions (dumps/b15F/emu/<session>/cap/f800A377C_N,
emulator breakpoint at the entry; gitignored, read through ${ROOT}/dumps).

The pak library calls are scripted on BOTH sides by small MIPS routines poked into free RDRAM
(0x807F0000.., zero in every capture) and entered from the library entry points (`j ROUTINE` poked
over the first two words of the ROM routine). Every routine takes the next 4-word entry of one shared
script table (cursor 0x807F0FF0, table 0x807F1000..), in call order:
  INITPAK  (osPfsInitPak 0x80009C10)  entry {v0, setq, idword, -}: v0 = the status; setq != 0 stores
           a0 into pfs->queue (+4: the real routine sets it once __osPfsGetStatus succeeded); idword != 0
           is stored at pfs->id (+0xC: a different pak).
  RET      (osMotorInit 0x8000A194, osMotorStop 0x8000A2F0, osPfsFreeBlocks 0x8000B240, the per-note
           call 0x8000A520, the note flush 0x800A21A4)  entry {v0, -, -, -}.
  CB       (the error callback: the pointer 0x80144008 is patched to it) entry {-, b, c, addr}: stores
           b to *(sp+0x10) (the retry byte sp+0x135), c to *(sp+0x14) (sp+0x136), and a zero byte at
           addr when addr != 0 (the record's +1, as the real dialog code does when the pak is given up).
osMotorInit / osMotorStop are in os_stubs.txt; their `logcall=` hook replaces the stub hook and lets the
poked code run (and logs the call into the compared call-log page). The REF ROM code and the C port see
the same routines and the same table, so the lines compare the real ROM behaviour of 0x800A377C on
every status the library can return. Output: cases_gate_harvest_z.txt (gating, evidence oracle).
"""
import os, sys

CUR, TAB, RBASE = 0x807F0FF0, 0x807F1000, 0x807F0000
ZERO, V0, A0, A1, T0, T1, T2, T3, SP, RA = 0, 2, 4, 5, 8, 9, 10, 11, 29, 31

def lui(rt, i): return 0x3C000000 | rt << 16 | (i & 0xFFFF)
def mem(op, rt, off, rs): return op << 26 | rs << 21 | rt << 16 | (off & 0xFFFF)
def lw(rt, off, rs): return mem(0x23, rt, off, rs)
def sw(rt, off, rs): return mem(0x2B, rt, off, rs)
def sb(rt, off, rs): return mem(0x28, rt, off, rs)
def addiu(rt, rs, i): return 0x24000000 | rs << 21 | rt << 16 | (i & 0xFFFF)
def beq(rs, rt, n): return 0x10000000 | rs << 21 | rt << 16 | (n & 0xFFFF)
def j(t): return 0x08000000 | ((t >> 2) & 0x3FFFFFF)
JRRA, NOP = 0x03E00008, 0
HI, LO = CUR >> 16, CUR & 0xFFFF

INITPAK = [lui(T0, HI), lw(T1, LO, T0), lw(V0, 0, T1), lw(T2, 4, T1),
           beq(T2, ZERO, 2), lw(T3, 8, T1), sw(A0, 4, A1),
           beq(T3, ZERO, 2), NOP, sw(T3, 0xC, A1),
           addiu(T1, T1, 16), JRRA, sw(T1, LO, T0)]
RET = [lui(T0, HI), lw(T1, LO, T0), lw(V0, 0, T1), addiu(T1, T1, 16), JRRA, sw(T1, LO, T0)]
CB = [lui(T0, HI), lw(T1, LO, T0),
      lw(T2, 4, T1), lw(T3, 0x10, SP), sb(T2, 0, T3),
      lw(T2, 8, T1), lw(T3, 0x14, SP), sb(T2, 0, T3),
      lw(T2, 12, T1), beq(T2, ZERO, 2), NOP, sb(ZERO, 0, T2),
      addiu(T1, T1, 16), JRRA, sw(T1, LO, T0)]
A_INITPAK, A_RET, A_CB = RBASE, RBASE + 0x100, RBASE + 0x200
LIB_INITPAK, LIB_RET = 0x80009C10, (0x8000A194, 0x8000A2F0, 0x8000B240, 0x8000A520, 0x800A21A4)
LOGCALL = "logcall=80009C10/1,8000A194/1,8000A2F0/0,8000B240/2,8000A520/3,800A21A4/2"

def words(a, ws): return ["0x%08X:4:0x%08X" % (a + 4 * i, w) for i, w in enumerate(ws)]

def ip(v0, q=1, idw=0): return (v0 & 0xFFFFFFFF, q, idw, 0)        # osPfsInitPak
def r(v0): return (v0 & 0xFFFFFFFF, 0, 0, 0)                        # a RET-routine call
def cb(b135=0, b136=0, clr=0): return (0, b135, b136, clr)           # the error callback

REC = lambda port: 0x80144030 + 772 * port

def line(dump, seq, patch=(), regs="", note=""):
    pk = words(A_INITPAK, INITPAK) + words(A_RET, RET) + words(A_CB, CB)
    pk += words(LIB_INITPAK, [j(A_INITPAK), NOP])
    for a in LIB_RET: pk += words(a, [j(A_RET), NOP])
    pk += words(CUR, [TAB])
    for i, e in enumerate(seq): pk += words(TAB + 16 * i, list(e))
    p = ["w:80144008:%08X" % A_CB] + list(patch)
    d = "${ROOT}/dumps/b15F/emu/" + dump
    s = "entry track_render_process %s.bin.gz %s.regs os=1 %s poke=%s patch=%s" % (d, d, LOGCALL, ",".join(pk), ",".join(p))
    if regs: s += " regs=" + regs
    return s + "  # " + note

CASES = []
def case(*a, **k): CASES.append(line(*a, **k))

# ---- the designed cases ----
PC0, PH0, PC10, RU0 = "pakcreate/cap/f800A377C_0", "pakhotplug/cap/f800A377C_0", "pakcreate/cap/f800A377C_10", "rumble/cap/f800A377C_0"
R0, R1, R2 = REC(0), REC(1), REC(2)
b = lambda a, v: "b:%08X:%X" % (a, v)
w = lambda a, v: "w:%08X:%X" % (a, v)
EN0, LK0 = b(0x8011EAE0, 0), b(0x8011194C, 0)
# --- entry gates
case(PC0, [], [EN0], note="poll disabled (0x8011EAE0 = 0): returns at once")
case(PH0, [ip(1, 0)], [b(0x8011EAE8, 1)], note="only port 1 serviced (0x8011EAE8 = 1)")
case(PH0, [ip(1, 0)], [b(0x8011EAE8, 0)], note="only port 0 serviced (0x8011EAE8 = 0)")
# --- block_9 / block_19 (no InitPak)
case(PC0, [], [b(R0 + 2, 0)], note="+2 = 0, +1 = 0, +4 = 0: nothing")
case(PC0, [], [b(R0 + 2, 0), b(R0 + 4, 1), b(R0 + 10, 1)], note="+1 = 0, +4, +A")
case(PC0, [], [b(R0 + 2, 0), b(R0 + 4, 1), b(R0 + 11, 1)], note="+1 = 0, +4, +B")
case(PC0, [], [b(R0 + 2, 0), b(R0 + 4, 1), b(R0 + 7, 1)], note="+1 = 0, +4, +7")
case(PC0, [], [b(R0 + 2, 0), b(R0 + 4, 1)], note="+1 = 0, +4: 0x800A3640 / 0x800A3724")
case(PC0, [], [b(R0 + 3, 1), b(R0 + 1, 1), b(R0 + 6, 1)], note="+3, +1, +6: Rumble Pak record cleared")
case(PC0, [], [b(R0 + 3, 1), b(R0 + 1, 1), b(R0 + 10, 1)], note="+3, +1, +A")
case(PC0, [], [b(R0 + 3, 1), b(R0 + 1, 1), b(R0 + 11, 1)], note="+3, +1, +B")
case(PC0, [], [b(R0 + 3, 1), b(R0 + 1, 1), b(R0 + 7, 1)], note="+3, +1, +7")
case(PC0, [], [b(R0 + 3, 1), b(R0 + 1, 1)], note="+3, +1: 0x800A3640 / 0x800A3724")
case(PC0, [], [b(R0 + 1, 1)], note="block_24 with +1 already set: skipped")
# --- InitPak statuses
case(PC0, [ip(0, 0)], note="InitPak before the queue is set (NOPACK forced)")
case(PC0, [ip(4)], note="InitPak CONTRFAIL")
case(PC0, [ip(2), r(1)], note="InitPak NEW_PACK: error cleared, new pak")
case(PC0, [ip(0), r(0)], note="InitPak ok, flush fails")
case(PC0, [ip(0), r(0)], [LK0], note="InitPak ok, flush fails, lock queue created")
case(PC0, [ip(0), r(1)], [LK0], note="InitPak ok, flush ok, lock queue created")
case(PC0, [ip(0), r(1)], [b(R0 + 7, 1)], note="+7: stop after the other-port loop")
case(PC0, [ip(0), r(1)], [b(R0 + 10, 1)], note="+A: stop after the other-port loop")
case(PC0, [ip(0), r(1), ip(0, 0)], [b(R0 + 8, 1)], note="+8: flush ok -> InitPak again")
# Rumble Pak (DEVICE 11 -> 10)
case(PC0, [ip(11), r(0)], note="Rumble Pak, osMotorInit ok: +6 set")
case(PC0, [ip(11), r(0)], [b(R0 + 6, 1)], note="Rumble Pak again: cleared")
case(PC0, [ip(10), r(1)], regs="a1:1", note="ID_FATAL, osMotorInit fails, arg1")
case(PC0, [ip(11), r(1), cb(0, 0, R0 + 1)], note="callback 10 gives up (+1 cleared)")
case(PC0, [ip(11), r(1), cb(0, 0, R0 + 1)], [LK0], note="callback 10 gives up, lock queue created")
case(PC0, [ip(11), r(1), cb(1, 0)], note="callback 10: +5 (sp135)")
case(PC0, [ip(11), r(1), cb(1, 0)], [LK0], note="callback 10: +5 (sp135), lock created")
case(PC0, [ip(11), r(1), cb(0, 0), ip(0, 0)], note="callback 10 -> 11 -> InitPak again")
case(PC0, [ip(11), r(1), cb(0, 0), ip(0, 0)], [LK0], note="callback 11, lock created")
case(PC0, [ip(11), r(1), cb(0, 1), ip(0), r(1)], note="sp136: InitPak ok")
case(PC0, [ip(11), r(1), cb(0, 1), ip(0), r(1)], [LK0], note="sp136: InitPak ok, lock created")
case(PC0, [ip(11), r(1), cb(0, 1), ip(11), r(1), cb(0, 0, R0 + 1)], note="sp136: still DEVICE, MotorStop fails -> 12 -> 10")
case(PC0, [ip(11), r(1), cb(0, 1), ip(11), r(0), cb(0, 0), ip(0, 0)], note="sp136: MotorStop ok -> 13 -> InitPak again")
# id compare / note scan / other ports
case(PC10, [ip(0), r(1)], [b(R0 + 1, 0), b(R0 + 10, 0)], note="same pak (id equal): note scan of the real list")
case(PC10, [ip(0)], [b(R0 + 1, 0), b(R0 + 10, 0), b(R0 + 7, 1)], note="same pak, +7")
case(PC10, [ip(0, 1, 0x11223344), r(1)], [b(R0 + 1, 0), b(R0 + 10, 0)], note="other pak (id differs)")
case(PC0, [ip(0, 1, 0x11223344), r(1), r(0)], [b(R1 + 4, 1), w(R1 + 0x18, 0x11223344)], note="the pak moved from port 1")
case(PC0, [ip(0, 1, 0x11223344), r(1), r(0)], [b(R1 + 4, 1), w(R1 + 0x18, 0x11223345)], note="port 1 holds another pak")
case(PC0, [ip(0), r(1), r(0)] + [r(0)] * 16, note="new pak, +8 = 0, no move: notes read (0x8000A520 x16)")
case(PC10, [ip(0), r(1), r(0)] + [r(0)] + [r(5)] * 15, [b(R0 + 1, 0), b(R0 + 10, 0), b(R0 + 4, 0), b(R0 + 8, 0)], note="notes read: real note 0 kept, the others fail")
# fake note lists in free RDRAM (0x807F2000..): link word -> node; node word 0 = next link (0 ends)
L1, L2, L3, N1, N2, N3, P, D = 0x807F2000, 0x807F2010, 0x807F2020, 0x807F2100, 0x807F2180, 0x807F2200, 0x807F2300, 0x807F2400
def node(n, nxt, port, note, off, p):
    return [w(n, nxt), b(n + 0x10, port), b(n + 0x11, note), w(n + 0x40, off), w(n + 0x48, p)]
SCAN = [w(L1, N1), w(L2, N2), w(L3, N3), w(P, D)] + node(N1, L2, 0, 1, 0, 0) + node(N2, L3, 0, 2, 0, P) + node(N3, 0, 0, 3, 4, P)
SCAN += ["h:%08X:2" % (R0 + 2 * 40 + 0x88), "h:%08X:3" % (R0 + 3 * 40 + 0x88), b(D + 5, 7)]
case(PC0, [ip(0), r(0), r(1)], [b(R0 + 4, 1), w(0x80144D68, L1)] + SCAN, note="same pak: note scan over 3 notes (no handle / clean / dirty byte)")
case(PC0, [ip(0), r(0), r(1)], [b(R0 + 4, 1), w(0x80144D68, L2)] + SCAN + ["h:%08X:0" % (R0 + 2 * 40 + 0x88), b(D + 4, 9)], note="same pak: note of length 0, dirty first byte")
case(PC0, [ip(0), r(0), r(1)], [b(R0 + 4, 1), b(R0 + 8, 1)], note="same pak, empty list, +8: flush ok, no reread")
# the pak moved from port 1 to port 0 (record copied, list re-pointed)
MOVE = [b(R1 + 4, 1), w(R1 + 0x18, 0x11223344), w(0x80144D78, L1), w(L1, N1)] + node(N1, L2, 1, 0, 0, 0) + [w(L2, N2)] + node(N2, 0, 1, 1, 0, 0)
case(PC0, [ip(0, 1, 0x11223344), r(1), r(0)], MOVE, note="moved pak, list of 2 handles, port 1 record idle")
case(PC0, [ip(0, 1, 0x11223344), r(1), r(0)], MOVE + [b(R1 + 1, 1)], note="moved pak, port 1 busy: +3 set")
case(PC0, [ip(0, 1, 0x11223344), r(1), r(0)], MOVE + [b(R1 + 1, 1), b(R1 + 5, 1)], note="moved pak, port 1 busy with +5")
NOTES = [w(R0 + 0x8C, 0x200), b(R0 + 0x96, 0x41), w(R0 + 40 + 0x8C, 0x100), b(R0 + 40 + 0x96, 0), w(R0 + 3 * 40 + 0x8C, 0x300)]
case(PC0, [ip(0), r(1), r(0)] + [r(0), r(0), r(0), r(7)] + [r(5)] * 12, NOTES, note="notes read: 2 handles made (extension / none), note 3 fails")
# the same scripts on the other pak sessions' boot captures
G0, H11, RU1 = "ghost2/cap/f800A377C_0", "pakhotplug/cap/f800A377C_11", "rumble/cap/f800A377C_1"
case(RU0, [ip(11), r(0)], note="rumble session boot: Rumble Pak found")
case(G0, [ip(0), r(1), r(0)] + [r(0)] * 16, note="ghost session boot: new pak, notes read")
case(G0, [ip(11), r(1), cb(0, 1), ip(11), r(1), cb(0, 0, R0 + 1)], note="ghost session boot: Rumble Pak retry given up")
case(H11, [], note="hotplug capture 11 as captured (+1, +3, +6)")
case(RU1, [ip(11), r(0)], [b(R0 + 1, 0), b(R0 + 2, 1), b(R0 + 3, 0)], note="rumble capture 1: Rumble Pak again")
# the loop covers ports 0..3 only: a set +1 byte at "port 4" (0x80144030 + 4 * 772 + 1) is never read or cleared
case(PC0, [ip(0), r(1)], [b(REC(4) + 1, 1)], note="byte after the 4 records left alone (port loop bound)")
# the move clears words +4 / +8 / +12 of the old port's 16-byte list slot (0x80144D60 + 16 * port): give them values
case(PC0, [ip(0, 1, 0x11223344), r(1), r(0)], MOVE + [w(0x80144D74, 0x66), w(0x80144D7C, 0x55), w(0x80144D6C, 0x44)], note="moved pak, old slot words set")
# notes read on port 1 (only port 1 serviced): the new handles carry port number 1
N1R = [b(0x8011EAE8, 1), b(0x80156D00, 1), b(R1 + 2, 1), w(R1 + 0x8C, 0x200), b(R1 + 0x96, 0x42), w(R1 + 2 * 40 + 0x8C, 0x80)]
case(PC0, [ip(0), r(1), r(0)] + [r(0)] * 16, N1R, note="port 1: new pak, notes read, 2 handles")
# the shadow frame is not zeroed in production: the per-port flag bytes must be cleared by the code itself
# (shadow stack below PP_STACK_TOP filled with 0xA5 on both sides; the ROM clears its own sp+0x130..0x133)
GARB = "0x8083F000:4:0xA5A5A5A5:960:4"
CASES.append(line(PH0, [ip(1, 0)], [b(0x8011EAE8, 1)], note="only port 1 serviced, stack filled with 0xA5").replace(" poke=", " poke=" + GARB + ",", 1))
CASES.append(line(PC0, [ip(0), r(1)], note="InitPak ok, flush ok, stack filled with 0xA5").replace(" poke=", " poke=" + GARB + ",", 1))

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "cases_gate_harvest_z.txt")
    with open(out, "w") as f:
        f.write("# cleanup lane Z (docs/128): GENERATED by gen_cases_z.py -- track_render_process 0x800A377C\n")
        for c in CASES: f.write(c + "\n")
    print("%d lines -> %s" % (len(CASES), out))
