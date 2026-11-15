#!/usr/bin/env python3
"""gen_cases_load.py [OUTDIR] — case files of oracle_load (load10 lane, docs/077 sec. 2).

States: the emulator captures of tools/gate/emu/capture_load10.py archived in
dumps/load10/emu/ (big-endian RDRAM .gz; real menus, no memory writes): car select (state
0x100), the first poll of state 0x40000 (req), every 10th poll of the load (state 0x80000;
v00 v03 v04 v06 v09 v14 v16 v18 c05) and the first race frame (grid) of all 31 runs.
Values that depend on the state (slot numbers, record pointers, venue names) are read from
the dump here. Writes cases_load_real.txt (each target at its real arguments on the real
states) and cases_load_pert.txt (designed perturbations; each line says what it is for)."""
import glob, gzip, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
EMU = os.path.join(ROOT, 'dumps', 'load10', 'emu')
_c = {}


def load(n):
    if n not in _c:
        _c[n] = gzip.open(os.path.join(EMU, n + '.bin.gz')).read()
    return _c[n]


def u8(d, a): return d[a & 0x7FFFFF]
def s8(d, a): v = u8(d, a); return v - 256 if v > 127 else v
def s16(d, a): return struct.unpack_from('>h', d, a & 0x7FFFFF)[0]
def u32(d, a): return struct.unpack_from('>I', d, a & 0x7FFFFF)[0]


def P(n): return '${DUMPS}/load10/emu/%s.bin.gz' % n


def dumps(kind):
    return sorted(os.path.basename(f)[:-7] for f in glob.glob(os.path.join(EMU, '*_%s*.bin.gz' % kind)))


SLOT = 0x80156D38
VT = 0x80143A10
GFX = 0x8002EB70
Q1, Q2 = 0x80035440, 0x80152770     # osRecvMesg queues of 0x800A5BB8 / 0x80096130 (OSMesgQueue: +8 validCount)


def slots(d):
    return [i for i in range(64) if u32(d, SLOT + 20 * i + 0xC)]


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else HERE
    real, pert = [], []
    grids = dumps('grid')
    grids = [g for g in grids if not g.endswith('grid4')]
    loads = dumps('load')
    cars, reqs = dumps('car'), dumps('req')

    # ---- 0x800A5BB8 slots_reset: real calls are the state changes (car select -> race load at
    # 0x800FB744, race -> front end): states car / req / grid; the queue 0x80035440 holds its
    # message there (the load dumps with an empty queue would block: not used for it)
    for n in cars + reqs + grids:
        d = load(n)
        if u32(d, Q1 + 8) == 1 and u32(d, Q2 + 8) == 1 and s16(d, GFX) == 0:
            real.append('slots_reset %s' % P(n))
    for n in ('v00_grid', 'v06_grid', 'v14_car'):
        d = load(n)
        ss = slots(d)
        pert.append('slots_reset %s stub=80007270:FFFFFFFF:a0.a1.a2,800075E0:0:a0.a1.a2  # osRecvMesg NOBLOCK == -1 -> the BLOCK receive (queue calls stubbed + logged)' % P(n))
        for k in (1, 2, 3, 6):
            pert.append('slots_reset %s poke=8002EB70:2:3 spin=%d  # gfx task in flight: the busy-wait loop runs (%d reads)' % (P(n), k, k))
        # a loaded slot with s8 +2 != 0 is kept (not released) but still counted
        for i in ss[:3] + ss[-3:]:
            pert.append('slots_reset %s poke=%X:1:1  # slot %d: s8 +2 != 0 -> not released' % (P(n), SLOT + 20 * i + 2, i))
        pert.append('slots_reset %s poke=%s  # every slot empty: no release, count 0' % (P(n), ','.join('%X:4:0' % (SLOT + 20 * i + 0xC) for i in ss)))
        poison = '801613B8:4:40000000,80140618:2:5A5A,801406B8:4:0,80156990:4:5A5A5A5A,80156CE0:4:5A5A5A5A,801613AC:4:5A5A5A5A,80156BAC:4:5A5A5A5A,801613B4:4:5A5A5A5A,8015B254:2:5,80140BDC:1:55'
        pert.append('slots_reset %s poke=%s  # every global the reset writes holds another value first (0x801613B8 = 2.0 ...)' % (P(n), poison))
        # the word after the 64-slot table (0x80157238 + 0xC) nonzero: a 65th slot must not be read
        pert.append('slots_reset %s poke=80157244:4:%X,8015723A:1:0  # memory after the slot table looks like a loaded slot' % (P(n), u32(d, SLOT + 20 * ss[0] + 0xC)))
        pert.append('slots_reset %s poke=8002EB70:4:01000500 spin=2  # count 0x0100, the halfword after it nonzero' % P(n))
        # the one-time language set-up of 0x800A5158 (latch s8 0x80118EE4 cleared): its resource request stubbed (logged)
        pert.append('slots_reset %s poke=80118EE4:1:0 stub=80097798:%X  # 0x800A5158 runs its one-time part' % (P(n), u32(d, 0x80140AF0)))
        # slot 0 released (its keep byte cleared) with the word before the table 0: a read at s - 0xC differs
        pert.append('slots_reset %s poke=80156D3A:1:0,80156D2C:4:0  # slot 0 released; the word 12 bytes before it is 0' % P(n))
        pert.append('slots_reset %s poke=%X:4:80100000,%X:1:1  # only slot 63 (kept, s8 +2) -> count 64' % (P(n), SLOT + 20 * 63 + 0xC, SLOT + 20 * 63 + 2))

    # ---- 0x80096130 slot_release(i): every loaded slot / an empty one, real states with the
    # queue 0x80152770 holding its message
    for n in cars + reqs + grids + loads:
        d = load(n)
        if u32(d, Q2 + 8) != 1 or s16(d, GFX) != 0:
            continue
        ss = slots(d)
        pick = ss if n in ('v00_grid', 'v06_grid', 'v14_grid', 'v18_grid', 'c05_grid', 'v00_car') else ss[::7] + ss[-2:]
        for i in sorted(set(pick)):
            real.append('slot_release %s args=%X' % (P(n), i))
        empty = [i for i in range(64) if i not in ss]
        if empty:
            real.append('slot_release %s args=%X  # empty slot: early return' % (P(n), empty[0]))
    for n in ('v00_grid', 'v06_grid'):
        d = load(n)
        i = slots(d)[5]
        for k in (1, 2, 4):
            pert.append('slot_release %s args=%X poke=8002EB70:2:1 spin=%d  # gfx task in flight: busy-wait (%d reads)' % (P(n), i, k, k))
        pert.append('slot_release %s args=%X poke=8002EB70:4:01000500 spin=2  # count 0x0100, the halfword after it nonzero' % (P(n), i))
        pert.append('slot_release %s args=%X poke=80152780:4:2  # heap lock queue with room for 2: the receive + send pair is visible' % (P(n), i))
        for j in (0, 1, 63):
            # the three directories hold nonzero bytes around the slot's 8 (only those 8 are cleared)
            pk = ','.join('%X:4:A5A5A5A5' % (b + 8 * j + o) for b in (0x801161F4, 0x80151AE8, 0x80138670) for o in (-4, 0, 4, 8))
            pert.append('slot_release %s args=%X poke=%X:4:%X,%s  # slot %d loaded, its directory entries and the neighbours poisoned' % (P(n), j, SLOT + 20 * j + 0xC, u32(d, SLOT + 0xC), pk, j))
        for i in (0, 1, 31, 63):
            pert.append('slot_release %s args=%X poke=%X:4:%X  # slot %d forced loaded (data pointer of slot 0)' % (P(n), i, SLOT + 20 * i + 0xC, u32(d, SLOT + 0xC), i))

    # ---- 0x800BB9B0 venue(idx, async, quiet): real calls 0x800FB81C (idx, 1, 0) every load
    # frame; 0x800FB808 / 0x800BC1E8 (idx, 0, 1) with +0 cleared (attract / re-setup)
    for n in loads + grids + reqs:
        d = load(n)
        v = s8(d, 0x8014978C)
        if s16(d, GFX) != 0:
            continue
        real.append('venue %s args=%X,1,0' % (P(n), v & 0xFFFFFFFF))
    for n in loads:
        d = load(n)
        if u8(d, VT) == 0 and u8(d, VT + 0x24) == 1 and s16(d, GFX) == 0:
            v = s8(d, 0x8014978C) & 0xFFFFFFFF
            real.append('venue %s args=%X,1,0 stub=800BB140:0:a0  # the real first one-time set-up (0x800BB140 stubbed: its loads DMA)' % (P(n), v))
            for pak in (0, 1):
                pert.append('venue %s args=%X,1,0 poke=80156994:1:%d stub=800BB140:0:a0  # first set-up, pak %d' % (P(n), v, pak, pak))
            pert.append('venue %s args=%X,0,1  # first set-up, quiet' % (P(n), v))
    for n in ('v00_grid', 'v03_grid', 'v04_grid', 'v06_grid', 'v09_grid', 'v14_grid', 'v16_grid', 'v18_grid', 'c05_grid'):
        d = load(n)
        v = s8(d, 0x8014978C) & 0xFFFFFFFF
        pert.append('venue %s args=%X,0,1 poke=80143A10:1:0  # 0x800BC1E8: one-time set-up again, quiet' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A10:1:0 stub=800BB140:0:a0  # one-time set-up, not quiet: 0x800BB140(0) (its resource loads: stubbed, logged)' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A10:1:0,801174B4:4:100  # set-up in state 0x100 (car select)' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0  # the shared resources again (synchronous, resident)' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,801174B4:4:100  # shared resources skipped in state 0x100' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,801174B4:4:8,80156994:1:0  # attract-only state 8, no pak: 0x44.. skipped' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,801174B4:4:8,80156994:1:1  # state 8 with the pak' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,80156994:1:0  # no expansion pak' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,80151AD0:2:2  # 2 viewports: 0x42 (+0x41)' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,80151AD0:2:2,80156994:1:0  # 2 viewports, no pak' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,8014A110:4:6  # mode 6: 0x4C, 0x3F' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,8014A110:4:4  # mode 4: 0x43' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,80143A10:1:0 stub=800BB140:0:a0,80097798:0  # shared + set-up' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A1F:1:0  # WHDR / GDAT / GTLD lookup again (relocated: +0x0E set)' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A1E:2:0  # relocation of the WHDR records again (+0x0E, +0x0F clear)' % (P(n), v))
        wh = u32(d, 0x801497FC)
        pert.append('venue %s args=%X,1,0 poke=80143A1E:2:0,%X:4:0  # WHDR count 0: no relocation' % (P(n), v, wh))
        pert.append('venue %s args=%X,1,0 poke=80143A1E:2:0,%X:4:1  # WHDR count 1: one record' % (P(n), v, wh))
        # outputs poisoned while their done flags are set: they must stay untouched
        pert.append('venue %s args=%X,1,0 poke=801497FC:4:11111111,80149818:4:22222222,80149770:4:33333333,801497C0:4:44444444,801526DC:4:55555555,80153F20:4:66666666,80149B80:4:77777777,80110680:2:9999  # every output poisoned, all done' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:4:0 stub=80097798:0  # shared requests again: +0x24..+0x27 all clear' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A2C:4:0 stub=80097798:%X  # request idx+0x9E again: +0x1C..+0x1F clear' % (P(n), v, u32(d, VT + 0x20)))
        pert.append('venue %s args=%X,1,0 poke=80143A24:4:0 stub=80097798:%X  # request idx+0x8B again: +0x14..+0x17 clear' % (P(n), v, u32(d, VT + 0x18)))
        pert.append('venue %s args=%X,1,0 poke=80143A14:4:0 stub=80097798:%X  # request idx+0x65 again: +0x04..+0x07 clear' % (P(n), v, u32(d, VT + 0x8)))
        for st in ('00200001', '00000101', '00200008'):
            pert.append('venue %s args=%X,1,0 poke=80143A10:1:0,801174B4:4:%s,80110680:2:9999 stub=800BB140:0:a0  # set-up in state 0x%s' % (P(n), v, st, st))
        for pak in (0, 1):
            pert.append('venue %s args=%X,1,0 poke=80143A10:1:0,80156994:1:%d,80110680:2:9999,80149B80:4:0 stub=800BB140:0:a0  # set-up, pak %d (battle overlay call on arenas / with the pak)' % (P(n), v, pak, pak))
            scorch = ','.join('%X:4:5A5A5A5A' % a for a in range(0x80399A70, 0x80399AD8, 4))
            pert.append('venue %s args=%X,1,0 poke=80143A10:1:0,80156994:1:%d,%s stub=800BB140:0:a0  # set-up, pak %d, the scorch state 0x80399A70.. poisoned: 0x8038A8CC runs or not' % (P(n), v, pak, scorch, pak))
            pert.append('venue %s args=%X,0,1 poke=80143A10:1:0,80156994:1:%d  # quiet set-up, pak %d' % (P(n), v, pak, pak))
        pert.append('venue %s args=%X,1,0 poke=80143A27:1:0  # data word 0x801526DC again' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A2F:1:0  # data word 0x80153F20 again' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A2F:1:0,80153F20:4:5A5A5A5A,801526DC:4:5A5A5A5A  # data word 0x80153F20 rewritten over poison' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:4:0,801174B4:4:00200001 stub=80097798:0  # shared requests, state word bit 0 set' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A2F:1:0,80143A2C:1:0,80152570:1:1  # mirrored: request idx+0xB1 (resident?)' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A2F:1:0,80143A2C:1:0  # request idx+0x9E again' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A24:1:0,80143A27:1:0  # request idx+0x8B again' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A1C:1:0,80143A1F:1:0,80143A1E:1:0  # request idx+0x78 again, relocation skipped? (+0x0E clear)' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A14:1:0  # request idx+0x65 again' % (P(n), v))
        # a requested resource not resident yet: the slot's loaded flag 0 -> return 0
        for off in (0x08, 0x10, 0x18, 0x20):
            sl = u32(d, VT + off)
            if sl < 64:
                pert.append('venue %s args=%X,1,0 poke=%X:1:0,80143A10:1:0  # slot %d (record +%X) not loaded yet -> 0' % (P(n), v, SLOT + 20 * sl + 1, sl, off))
        # venue-index branches of the shared requests: idx 0x12 / a track / an arena (args only)
        for iv in (0, 5, 6, 13, 14, 0x12):
            pert.append('venue %s args=%X,1,0 poke=80143A34:1:0  # shared requests for idx %d (venue byte unchanged)' % (P(n), iv, iv))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,8014978C:1:3  # 0x8014978C read separately: track' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A34:1:0,8014978C:1:9  # 0x8014978C: arena' % (P(n), v))
        pert.append('venue %s args=%X,1,0 poke=80143A10:1:0,8014978C:1:7 stub=800BB140:0:a0  # set-up: 0x8014978C arena, entry track' % (P(n), v))

    # ---- 0x800F6AB8 ghosts: game mode 2 only (real states are mode 0/4/5/6: the early return)
    for n in grids + reqs:
        real.append('ghosts %s  # mode %d: early return' % (P(n), u32(load(n), 0x8014A110)))
    G = 0x807F0000      # synthetic ghost records (the framebuffer page: nothing here reads it)
    for n in ('v00_req', 'v00_grid', 'c05_req', 'v03_grid', 'v14_grid', 'v06_grid'):
        d = load(n)
        # mode 2; the heap lock 0x80152770 free (it holds its message: in the req dumps the
        # loader thread has it, the ROM's main thread would wait there until it is released)
        base = '8014A110:4:2,80152778:4:1,' + ','.join('%X:4:5A5A5A5A' % a for a in list(range(0x80142530, 0x80142530 + 0x58 * 4, 4)) + list(range(0x80140A18, 0x80140A18 + 0x30 * 4, 4)))
        tabs = ['80114734:1:1'] + ['%X:4:%X' % (0x801409F0 + 4 * i, 0x80140A18 + 0x30 * i) for i in range(4)] + \
               ['%X:4:%X' % (0x80142500 + 4 * i, 0x80142530 + 0x58 * i) for i in range(4)]
        pert.append('ghosts %s poke=%s  # mode 2, first time (0x80114734 = 0): slot tables, 2 human ghost headers' % (P(n), base))
        pert.append('ghosts %s poke=%s,80156994:1:0  # no pak: n = 2' % (P(n), base))
        pert.append('ghosts %s poke=%s,%s  # tables already set' % (P(n), base, ','.join(tabs)))
        pert.append('ghosts %s poke=%s,80114650:1:1  # attract: 1 human, no time budget alloc' % (P(n), base))
        pert.append('ghosts %s poke=%s,80152570:1:1  # mirrored track: row 6 + track' % (P(n), base))
        pert.append('ghosts %s poke=%s,8014A108:2:0  # no human' % (P(n), base))
        pert.append('ghosts %s poke=%s,8014A108:2:2  # two humans' % (P(n), base))
        pert.append('ghosts %s poke=%s,8014978C:1:3,80153E89:1:5  # track 3, car 5' % (P(n), base))
        # saved-ghost list: e = *(0x80152698 + 4 i) for i >= humans; the binder 0x800CBF2C
        # (IPA s1 = e, s0, s3) is stubbed on both sides (logged: s1 s0 s3): its v0 is the branch
        hdr, ent, e = G + 0x200, G + 0x40, G
        pk = [base, '%X:4:%X' % (0x80152698 + 4, e), '%X:4:%X' % (e, ent),
              '%X:4:%X' % (ent + 0x24, G + 0x100), '%X:4:%X' % (G + 0x100, 0x12345678),
              '%X:4:%X' % (ent + 0x28, G + 0x110), '%X:4:%X' % (G + 0x110, hdr),
              '%X:4:%X' % (hdr + 4, 0x00010203), '%X:4:%X' % (hdr + 8, 0x07094A4B), '%X:4:%X' % (hdr + 0xC, 0x4C4D4E4F),
              '%X:4:%X' % (hdr + 0x10, 0x50515253), '%X:4:%X' % (hdr + 0x14, 0x14E84142), '%X:4:%X' % (hdr + 0x18, 0x43444546),
              '%X:4:%X' % (hdr + 0x1C, 0x47484900), '%X:4:%X' % (hdr + 0x34, 0x40490FDB), '%X:4:5A5A5A5A' % (hdr + 0x50)]
        pk1 = pk + ['%X:4:0' % (0x80152698 + 8), '%X:4:0' % (0x80152698 + 12)]
        B = 'stub=800CBF2C:%d:s1.s0.s3'
        pert.append('ghosts %s poke=%s %s  # one saved ghost bound: becomes car 1 (record, option tables, car slot)' % (P(n), ','.join(pk1), B % 1))
        pert.append('ghosts %s poke=%s %s  # the binder refuses it: the list moves up' % (P(n), ','.join(pk1), B % 0))
        pert.append('ghosts %s poke=%s,%s %s  # bound, tables already set' % (P(n), ','.join(pk1), ','.join(tabs), B % 1))
        pert.append('ghosts %s poke=%s,80156994:1:0 %s  # bound, no pak (n = 2)' % (P(n), ','.join(pk1), B % 1))
        pk2 = pk + ['%X:4:%X' % (0x80152698 + 8, e), '%X:4:0' % (0x80152698 + 12)]
        pert.append('ghosts %s poke=%s,80156994:1:1 %s  # two saved ghosts (n = 4 with the pak)' % (P(n), ','.join(pk2), B % 1))
        pert.append('ghosts %s poke=%s,80156994:1:1,80114650:1:1 %s  # attract with saved ghosts' % (P(n), ','.join(pk2), B % 1))
        pk3 = pk + ['%X:4:%X' % (0x80152698 + 8, e), '%X:4:%X' % (0x80152698 + 12, e)]
        pert.append('ghosts %s poke=%s,80156994:1:1 %s  # three refused: list compaction to the end' % (P(n), ','.join(pk3), B % 0))
        pert.append('ghosts %s poke=%s,80156994:1:1 %s  # three bound: cars 1..3' % (P(n), ','.join(pk3), B % 1))
        pert.append('ghosts %s poke=%s,80156994:1:1,8014A108:2:0 %s  # no human, three bound' % (P(n), ','.join(pk3), B % 1))

    # ---- 0x800AEB54 visibility (load_frame.c): every race frame; real: all first race frames
    # (battle: flag 0x801613A8 = 1, 2 humans; others return after the clear)
    for n in grids:
        real.append('visibility %s' % P(n))
    PR = 0x80152818
    for n in ('v06_grid', 'v09_grid', 'v13_grid', 'v00_grid'):
        d = load(n)
        b = '8014A110:4:6,801613A8:1:1,801613C0:4:5A5A5A5A,801613C4:4:5A5A5A5A,801613C8:4:5A5A5A5A,801613CC:4:5A5A5A5A,801613D0:1:77,801613BF:1:77'
        pert.append('visibility %s poke=%s  # battle, matrix poisoned (16 bytes cleared, neighbours kept)' % (P(n), b))
        pert.append('visibility %s poke=%s,801613A8:1:0  # flag off' % (P(n), b))
        pert.append('visibility %s poke=%s,8014A110:4:0  # not battle' % (P(n), b))
        for h in (1, 2, 3, 4):
            pert.append('visibility %s poke=%s,8014A108:2:%X  # %d humans' % (P(n), b, h, h))
        # players 1..3 placed at player 0 (+0 / +200 / far): a free and a blocked line
        x, y, z = (u32(d, PR + 8), u32(d, PR + 0xC), u32(d, PR + 0x10))
        for k, dx in enumerate((0, 0x41200000, 0x45000000)):
            pk = ','.join('%X:4:%X,%X:4:%X,%X:4:%X' % (PR + 0x3B8 * j + 8, x if not dx else dx, PR + 0x3B8 * j + 0xC, y, PR + 0x3B8 * j + 0x10, z) for j in (1, 2, 3))
            for h in (2, 3, 4):
                pert.append('visibility %s poke=%s,8014A108:2:%X,%s  # %d humans, players 1-3 at x variant %d' % (P(n), b, h, pk, h, k))

    # ---- 0x800AD4C8 edge_near (load_frame.c): a0 = edge vector e, a1 = point p, a2 = out, f18 =
    # the squared tolerance (its callers in 0x800C3AD0 pass f32 0x80123F70 / 74 / 78, read here)
    import itertools
    E, Pp, O = 0x807F1000, 0x807F1020, 0x807F1040
    def fb(x): return struct.unpack('>I', struct.pack('>f', x))[0]
    for n in ('v00_grid', 'v06_grid', 'v14_grid'):
        d = load(n)
        tols = [u32(d, 0x80123F70), u32(d, 0x80123F74), u32(d, 0x80123F78), fb(0.0), fb(1e9)]
        vecs = [(10.0, 0.0), (0.0, 10.0), (3.0, -4.0), (-7.5, 2.25), (0.0, 0.0)]
        pts = [(1.0, 1.0), (-5.0, -5.0), (20.0, 20.0), (3.0, -4.0), (-1.0, 12.0), (0.5, 0.25)]
        for (ex, ez), (px, pz), tol in itertools.product(vecs, pts, tols):
            pk = '%X:4:%X,%X:4:5A5A5A5A,%X:4:%X,%X:4:%X,%X:4:5A5A5A5A,%X:4:%X,%X:4:5A5A5A5A,%X:4:5A5A5A5A,%X:4:5A5A5A5A' % (
                E, fb(ex), E + 4, E + 8, fb(ez), Pp, fb(px), Pp + 4, Pp + 8, fb(pz), O, O + 4, O + 8)
            pert.append('edge_near %s args=%X,%X,%X,%X poke=%s  # e (%g, %g) p (%g, %g) tol bits %08X' % (P(n), E, Pp, O, tol, pk, ex, ez, px, pz, tol))
        for (ex, ez), (px, pz) in itertools.product(vecs[:4], pts[:4]):
            pk = '%X:4:%X,%X:4:%X,%X:4:%X,%X:4:%X' % (E, fb(ex), E + 8, fb(ez), Pp, fb(px), Pp + 8, fb(pz))
            pert.append('edge_near %s args=%X,%X,%X,%X poke=%s  # out aliases e' % (P(n), E, Pp, E, tols[0], pk))
            pert.append('edge_near %s args=%X,%X,%X,%X poke=%s  # out aliases p' % (P(n), E, Pp, Pp, tols[1], pk))
        pert.append('edge_near %s args=%X,%X,%X,%X poke=801141B0:4:%X,801141B8:4:%X,%X:4:%X,%X:4:%X,%X:4:%X,%X:4:%X  # t == 0 exactly (boundary of t < 0), table words poisoned' % (P(n), E, Pp, O, tols[0], fb(123.0), fb(-77.0), E, fb(10.0), E + 8, fb(0.0), Pp, fb(0.0), Pp + 8, fb(5.0)))
        pert.append('edge_near %s args=%X,%X,%X,%X poke=801141B0:4:%X,801141B8:4:%X,%X:4:%X,%X:4:%X,%X:4:%X,%X:4:%X  # t < 0 with the table words poisoned' % (P(n), E, Pp, O, tols[0], fb(123.0), fb(-77.0), E, fb(10.0), E + 8, fb(0.0), Pp, fb(-5.0), Pp + 8, fb(1.0)))

    # ---- comparators: (a, b) pointers to names; 0x8008AD48 compares the strings at +4 (venue
    # world header records, 20 bytes); 0x8009508C the strings themselves (texture directory)
    for n in ('v00_grid', 'v03_grid', 'v06_grid', 'v14_grid', 'v18_grid'):
        d = load(n)
        rec = u32(d, 0x80149818)
        cnt = u32(d, u32(d, 0x801497FC))
        idx = [0, 1, 2, cnt // 2, cnt - 2, cnt - 1] if cnt > 3 else list(range(cnt))
        for i in idx:
            for j in idx:
                real.append('cmp_name4 %s args=%X,%X' % (P(n), rec + 20 * i, rec + 20 * j))
                real.append('cmp_name %s args=%X,%X' % (P(n), rec + 20 * i + 4, rec + 20 * j + 4))
        # strings that differ only at +0 / +3 (bytes outside the compared part)
        pert.append('cmp_name4 %s args=%X,%X poke=%X:4:41424344  # +0..3 differ, names equal -> 0' % (P(n), rec, G, G))
        pert.append('cmp_name %s args=%X,%X poke=%X:4:41424300,%X:4:41424400  # first differing char at 2' % (P(n), G, G + 8, G, G + 8))
        pert.append('cmp_name %s args=%X,%X poke=%X:4:41424300,%X:4:41424300  # equal' % (P(n), G, G + 8, G, G + 8))
        pert.append('cmp_name4 %s args=%X,%X poke=%X:4:0,%X:4:41000000,%X:4:0,%X:4:42000000  # +4 strings "A" vs "B"' % (P(n), G, G + 16, G, G + 4, G + 16, G + 20))
        pert.append('cmp_name4 %s args=%X,%X poke=%X:4:0,%X:4:42000000,%X:4:0,%X:4:41000000  # "B" vs "A"' % (P(n), G, G + 16, G, G + 4, G + 16, G + 20))

    # every venue perturbation that makes the loader request a resource again also runs with the
    # request 0x80097798 stubbed (returns the slot the record already holds; logged a0..a3): the
    # unstubbed line is INVALID when the resource is not resident (cartridge DMA in mipsi)
    twins = []
    for l in pert:
        if l.startswith('venue ') and 'stub=' not in l:
            n = l.split()[1].split('/')[-1][:-7]
            d = load(n)
            sl = u32(d, VT + 0x20)
            body, _, com = l.partition('#')
            twins.append('%s stub=80097798:%X  #%s (request stubbed)' % (body.rstrip(), sl, com))
    pert += twins
    os.makedirs(out, exist_ok=True)
    hdr = '# generated by gen_cases_load.py (docs/077 sec. 2): %s\n'
    open(os.path.join(out, 'cases_load_real.txt'), 'w').write(hdr % 'real calls on real states' + '\n'.join(real) + '\n')
    open(os.path.join(out, 'cases_load_pert.txt'), 'w').write(hdr % 'designed perturbations' + '\n'.join(pert) + '\n')
    print('real %d, pert %d' % (len(real), len(pert)))


if __name__ == '__main__':
    main()
