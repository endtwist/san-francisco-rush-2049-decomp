#!/usr/bin/env python3
"""gen_cases_boot.py — writes test/cases_boot.txt for oracle_boot.

Real emulator states (dumps/m64ctl: front end a1/c1/fr_900/menu_dl_main/
rdram_carselect/s_before; race rdram_race/rdram_race3/ai_live/rdram_T4) plus
designed perturbations that drive every ROM branch outcome of each boot hand
port. Fake OS structures (tasks, timers, queues) go to 0x807F0000.., a page
that is zero in every archived dump. Callees the interpreter cannot run (a
message send that would wake a thread ends in `eret`; RCP / COP0 hardware)
are stubbed identically on both sides (stub=ADDR[:V0]); they are not under
test here (their own ports are tested where they are ported).
usage: python3 gen_cases_boot.py > cases_boot.txt"""
import itertools

FE = ['a1', 'c1', 'fr_900', 'menu_dl_main', 'rdram_carselect', 's_before']
RACE = ['rdram_race', 'rdram_race3', 'ai_live', 'rdram_T4']
ALL = FE + RACE
SC = 0x8002E8E8
T0, T1, T2 = 0x807F0000, 0x807F0100, 0x807F0200      # fake tasks
SPP, DPP = 0x807F0F00, 0x807F0F04                     # out pointers
MQ = 0x807F0800                                       # fake message queue
SEND, JAM, RECV = '800075E0/3', '80007440/3', '80007270/3'
HW_SP = ['8000794C/1', '80007AB4/1', '80007B00/1', '80007810', '80007B80', '80007730/1']
out = []


def d(name):
    if name.startswith('fx:'):   # game/frontend/fixtures (gzip'd emulator dumps of each front-end screen)
        return '${DUMPS}/../game/frontend/fixtures/%s.bin.gz' % name[3:]
    return '${DUMPS}/m64ctl/%s.bin' % name


def case(fn, dump, args=None, pokes=None, stubs=None, note='', stop=None):
    s = '%s %s' % (fn, d(dump))
    if pokes:
        s += ' poke=' + ','.join('%08X:%d:%X' % p for p in pokes)
    if args is not None:
        s += ' args=' + ','.join(a if isinstance(a, str) else '%X' % (a & 0xFFFFFFFF) for a in args)
    if stubs:
        s += ' stub=' + ','.join(stubs)
    if stop:
        s += ' stop=' + stop
    if note:
        s += '  # ' + note
    out.append(s)


def task(base, state=0, flags=0, fb=0x80200000, typ=1, nxt=0, mq=MQ, msg=0x1234):
    return [(base + 0, 4, nxt), (base + 4, 4, state), (base + 8, 4, flags), (base + 0xC, 4, fb),
            (base + 0x10, 4, typ), (base + 0x38, 4, 0x80300000), (base + 0x3C, 4, base + 0x60),
            (base + 0x60, 4, 0), (base + 0x64, 4, 0x1000), (base + 0x50, 4, mq), (base + 0x54, 4, msg)]


def sc_lists(gfx=0, aud=0, gtail=None, atail=None, rsp=0, rdp=0, frame=None, audio=None):
    p = [(SC + 0x268, 4, gfx), (SC + 0x264, 4, aud), (SC + 0x270, 4, gfx if gtail is None else gtail),
         (SC + 0x26C, 4, aud if atail is None else atail), (SC + 0x274, 4, rsp), (SC + 0x278, 4, rdp)]
    if frame is not None:
        p.append((SC + 0x27C, 4, frame))
    if audio is not None:
        p.append((SC + 0x280, 4, audio))
    return p


# ---- scheduler ----------------------------------------------------------------
for dm in ALL:
    case('on_retrace', dm, [SC], stubs=[SEND, '80007590'], note='real state')
for pend, last, fr in [(0x80200000, 0, 10), (0x80200000, 9, 10), (0x80200000, 8, 10), (0, 0, 10)]:
    for dm in ['c1', 'rdram_race']:
        case('on_retrace', dm, [SC], pokes=[(0x8002AFA4, 4, pend), (0x8002AFA8, 4, last), (SC + 0x27C, 4, fr)],
             stubs=[SEND, '80007590'], note='pending fb %X, frames since swap %d' % (pend, fr + 1 - last))
case('on_retrace', 'c1', [SC], pokes=[(SC + 0x260, 4, 0)], stubs=[SEND], note='no clients')

for cur, nxt, pend, last in [(1, 1, 0, 0), (1, 2, 0, 0), (1, 1, 0x80200000, 9), (1, 1, 0x80200000, 5)]:
    for t in (0, T0):
        case('task_ready', 'c1', [SC, t], pokes=[(0x8002AFA4, 4, pend), (0x8002AFA8, 4, last), (SC + 0x27C, 4, 10)],
             stubs=['80007790:%X' % cur, '800077D0:%X' % nxt], note='cur %d next %d' % (cur, nxt))

for st, fl, typ, last in [(0, 0x60, 1, 0), (0, 0x60, 1, 9), (0, 0x40, 1, 0), (0, 0x20, 1, 0), (0, 0, 2, 0),
                          (1, 0x60, 1, 0), (2, 0, 1, 0), (3, 0, 2, 0), (0, 0x60, 2, 0)]:
    for dm in ['c1', 'rdram_race']:
        case('task_complete', dm, [SC, T0], pokes=task(T0, st, fl, typ=typ) + [(0x8002AFA8, 4, last), (SC + 0x27C, 4, 10)],
             stubs=[SEND, '80007590'], note='state %d flags %X type %d' % (st, fl, typ))

for typ, tail, fl in itertools.product((1, 2), (0, T1), (0, 1, 2, 3, 7)):
    pk = task(T0, 0, fl, typ=typ) + task(T1, typ=typ)
    pk += [(SC + (0x26C if typ == 2 else 0x270), 4, tail), (SC + 0x280, 4, 0)]
    case('append_list', 'c1', [SC, T0], pokes=pk, note='type %d tail %X flags %d' % (typ, tail, fl))

stub_exec = HW_SP + ['800073B0:0']
for sp, dp, typ, st in [(T0, T0, 1, 0), (T0, T0, 1, 0x20), (T0, 0, 2, 0), (0, T1, 1, 0), (T0, T1, 1, 0), (0, 0, 1, 0)]:
    case('exec', 'c1', [SC, sp, dp], pokes=task(T0, st, 3, typ=typ) + task(T1, 0, 3, typ=1), stubs=stub_exec,
         note='sp %X dp %X type %d state %X' % (sp, dp, typ, st))
for typ in (1, 2):
    case('yield', 'c1', [SC], pokes=task(T0, 0, 3, typ=typ) + [(SC + 0x274, 4, T0)], stubs=['80007B80'], note='type %d' % typ)

# __scSchedule: doAudio x avail x gfx kind x state
for dm in ['c1']:
    for audio, av in itertools.product((0, 1), (0, 1, 2, 3)):
        for gfl, gst in [(0x10 | 3, 0), (3, 0x20 | 1), (3, 0x20), (3, 0), (2, 2), (2, 1), (6, 1), (7, 0), (1, 0), (4, 0), (0x13, 0)]:
            pk = task(T0, gst, gfl, typ=1, nxt=0) + task(T1, 0, 0, typ=2, nxt=0)
            pk += sc_lists(gfx=T0, aud=T1, audio=audio) + [(0x8002AFA4, 4, 0), (SPP, 4, 0), (DPP, 4, 0)]
            case('schedule', dm, [SC, SPP, DPP, av], pokes=pk, stubs=['80007790:1', '800077D0:1'],
                 note='doAudio %d avail %d gfx flags %X state %X' % (audio, av, gfl, gst))
    pk = sc_lists(gfx=0, aud=T1, audio=1) + task(T1, 0, 0, typ=2, nxt=T2) + task(T2, 0, 0, typ=2)
    case('schedule', 'c1', [SC, SPP, DPP, 3], pokes=pk, stubs=['80007790:1', '800077D0:1'], note='audio list of 2')
    pk = sc_lists(gfx=T0, aud=0, audio=0) + task(T0, 0, 3, typ=1)
    case('schedule', 'c1', [SC, SPP, DPP, 3], pokes=pk, stubs=['80007790:1', '800077D0:2'], note='gfx not ready')

for st, fl, yielded in [(0x10, 3, 1), (0x10, 3, 0), (0x10, 2, 1), (0, 3, 0), (2, 0x40, 0), (0, 0, 0)]:
    for typ in (1, 2):
        pk = task(T0, st, fl, typ=typ) + sc_lists(gfx=0, aud=0, rsp=T0, rdp=0, audio=0)
        case('handle_rsp', 'c1', [SC], pokes=pk, stubs=[SEND, '80007730:%X/1' % yielded, '80007590', '80007790:1', '800077D0:1', '800073B0:0'] + HW_SP[:4],
             note='state %X flags %X yielded %d type %d' % (st, fl, yielded, typ))
for st, typ, more in [(1, 1, 0), (3, 1, 0), (1, 2, 0), (1, 1, 1)]:
    pk = task(T0, st, 0 if more else 0x60, typ=typ) + sc_lists(gfx=T1 if more else 0, aud=0, rsp=0, rdp=T0, audio=0) + task(T1, 0, 3, typ=1)
    case('handle_rdp', 'c1', [SC], pokes=pk + [(0x8002AFA4, 4, 0)], stubs=[SEND, '80007590', '80007790:1', '800077D0:1', '800073B0:0'] + HW_SP[:4],
         note='state %X type %d queued gfx %d' % (st, typ, more))
for dm in ['c1', 'rdram_race']:
    case('main_cmd', dm, [SC], stubs=['80007270:FFFFFFFF/3'] + HW_SP[:4] + ['80007790:1', '800077D0:1'], note='empty command queue')
    case('main_cmd', dm, [SC], pokes=sc_lists(gfx=0, aud=T1, rsp=T0, audio=1) + task(T0, 0, 3, typ=1) + task(T1, typ=2),
         stubs=['80007270:FFFFFFFF/3', '80007B80'], note='audio pending, RSP busy -> yield')
    case('main_cmd', dm, [SC], pokes=sc_lists(gfx=T0, aud=0, rsp=0, rdp=0, audio=0) + task(T0, 0, 3, typ=1),
         stubs=['80007270:FFFFFFFF/3', '80007790:1', '800077D0:1', '800073B0:0'] + HW_SP, note='gfx ready -> exec')
    # one queued command (ROM osRecvMesg on a non-empty queue with no waiter)
    q = SC + 0x78
    case('main_cmd', dm, [SC], pokes=[(q + 0, 4, 0x8002C3D0), (q + 4, 4, 0x8002C3D0), (q + 8, 4, 1), (q + 0xC, 4, 0), (q + 0x10, 4, 8),
                                      (q + 0x14, 4, SC + 0x90), (SC + 0x90, 4, T0)] + task(T0, 0, 3, typ=1) + sc_lists(rsp=T1, rdp=T1, audio=0),
         stubs=HW_SP + ['80007790:1', '800077D0:1'], note='one command queued')

for c in (0, 1, 2, 3):
    for dm in ['c1', 'rdram_race']:
        case('vi_mode_tick', dm, pokes=[(0x8002B010, 2, c)], note='countdown %d' % c)
case('vi_mode_tick', 'c1', pokes=[(0x8002B010, 2, 1), (0x8002B014, 4, 0x8002B1B0), (0x8002EBFC, 4, 0x8002B1B0)], note='same mode -> unblank')
case('vi_mode_tick', 'c1', pokes=[(0x8002B010, 2, 1), (0x8002B014, 4, 0x8002B1B0 + 0x50 * 2), (0x8002EBFC, 4, 0x8002B1B0)], note='other mode')

for mode, fields in [(0, 1), (14, 2), (0x10E, 1)]:
    # the game's scheduler record (the only one the game makes: its queues and thread are the platform's objects of that record)
    case('create_sched', 'c1', [SC, 0x807F0300, 0xC, mode, fields],
         pokes=[(SC + o, 4, 0xA5A5A5A5) for o in range(0x260, 0x284, 4)] + [(0x8002EB70, 2, 7)],
         stubs=['80006A30/1', '80006D40/1', '80006DA0/1', '80006E10/3', '80006ED0/3', '80006F30/6', '80007080/1'], note='mode %X fields %d' % (mode, fields))
for tv in (0, 1, 2):
    case('vi_mode_index', 'c1', pokes=[(0x80000300, 4, tv)], note='osTvType %d' % tv)

# ---- game_loop: every callee stubbed: only its own control flow is compared --
GL = ['800C9AE0', '800EDDC0', '800C997C', '800B37E8:4321/4', '800B358C/1', '800CA3B4', '800FD238', '800DB81C', '800F733C',
      '800B0868', '800B811C', '800A04C4/1', '800FBF88', '800FBC30']
for dm in ALL:
    case('game_loop', dm, pokes=[(0x8002EB70, 2, 0)], stubs=GL, note='real state')
for st, prev, run, first in itertools.product((0x2, 0x200000, 0x400000, 0x40000, 0x80000000, 0x1), (None, 'same'), (0, 1), (0, 1)):
    pk = [(0x801174B4, 4, st), (0x801174B8, 4, st if prev else st ^ 0x10), (0x801170FC, 4, run), (0x801146EC, 1, first), (0x8002EB70, 2, 0)]
    case('game_loop', 'rdram_race', pokes=pk, stubs=GL, note='state %X prev %s run %d first %d' % (st, prev, run, first))
# references/boot-and-threads.md audit: the per-pass input latch 0x80149438 is zero in every dump -> make it stale
for st, prev in [(0x10, 0x20), (0x200000, 0x10), (0x2, 0x4)]:
    pk = [(0x801174B4, 4, st), (0x801174B8, 4, prev), (0x80149438, 4, 0x5A5A5A5A), (0x801497C8, 4, 0x13572468), (0x801497F4, 4, 0x01010101),
          (0x8002EB70, 2, 0)]
    case('game_loop', 'c1', pokes=pk, stubs=GL, note='state change %X -> %X, stale input latch' % (prev, st))
for frames, mask, handle in itertools.product((0, 20000), (0, 1), (0, 0x77)):
    pk = [(0x80111958, 4, 0), (SC + 0x27C, 4, frames), (0x801174B4, 4, 0x10 if mask else 0x100), (0x801174B8, 4, 0x10 if mask else 0x100),
          (0x801146E8, 4, handle), (0x8002EB70, 2, 0)]
    case('game_loop', 'c1', pokes=pk, stubs=GL, note='menu-sound frames %d mask %d handle %X' % (frames, mask, handle))
case('game_loop', 'c1', pokes=[(0x80111958, 4, 0x1000), (SC + 0x27C, 4, 0x10), (0x801146E8, 4, 0), (0x801174B4, 4, 0x100), (0x801174B8, 4, 0x100), (0x8002EB70, 2, 0)],
     stubs=GL, note='frame delta negative (unsigned)')

# ---- decompressor lock --------------------------------------------------------
for inited in (0, 1):
    for blk, v in [(1, 0), (0, 0), (0, 'FFFFFFFF')]:
        case('lock_take', 'c1', [blk], pokes=[(0x8002B030, 1, inited)], stubs=['80007270:%s/3' % v, SEND], note='init %d block %d recv %s' % (inited, blk, v))
case('lock_give', 'c1', stubs=[SEND])
case('lock_give', 'c1', pokes=[(0x8002F190 + 8, 4, 0)], note='ROM osSendMesg on the empty lock (no waiter)')
case('lock_init', 'c1', stubs=[SEND])
case('lock_init', 'c1', note='ROM osSendMesg on the new lock')

# ---- the decompressor wrappers 0x80002660 / 0x800026C0 (batch 13): lock_take (blocking) -> decoder
# endpoint -> lock_give, the decoder's return; or 0 when the lock is not taken. Lock and decoder stubbed and logged.
for dm in ('c1', 'a1', 'rdram_race'):
    for took in (1, 0):
        for ret in (0x1234, 0, 0xFFFFFFFF):
            case('lzss_wrap', dm, [0x00ABC000 + ret % 7, 0x80300000 + 0x40 * took], stubs=['80002598:%X/1' % took, '80004AFC:%X/2' % ret, '8000262C'],
                 note='lock %d decoder returns %X' % (took, ret))
            case('inflate_wrap', dm, [0x00B0CB10 + ret % 5, 0x80086A50 + 0x40 * took, 0x80380000 + took], stubs=['80002598:%X/1' % took, '80006814:%X/3' % ret, '8000262C'],
                 note='lock %d inflate returns %X' % (took, ret))
    case('lzss_wrap', dm, [0x00ABC000, 0x80300000], stubs=['80002598:2/1', '80004AFC:77/2', '8000262C'], note='lock_take returns 2 (non-zero)')
    case('inflate_wrap', dm, [0x00B0CB10, 0x80086A50, 0], stubs=['80002598:FFFFFFFF/1', '80006814:55/3', '8000262C'], note='lock_take returns -1 (non-zero)')

# ---- osAiSetNextBuffer 0x8000BE70 (batch 13): the audio lane's hand port. hdwrBugFlag u8 0x8002C3C0
# (set -> the DMA start is vaddr - 0x2000; new value: (vaddr + len) & 0x1FFF == 0); AI_DRAM_ADDR / AI_LEN are MMIO
# (not RDRAM) on the ROM side, host variables on the port side. __osAiDeviceBusy reads AI_STATUS (MMIO, 0 in mipsi).
for dm in ('c1', 'rdram_race', 'a1'):
    for flag in (0, 1, 0x80):
        for va, ln in ((0x80200000, 0x2000), (0x80201000, 0x0F00), (0x8027F000, 0x1000), (0x80123456, 0x0AAA), (0xA0300000, 0x4000)):
            case('ai_next', dm, [va, ln], pokes=[(0x8002C3C0, 1, flag)], note='flag %X buffer %X + %X' % (flag, va, ln))
        # the DMA start address only reaches AI_DRAM_ADDR (MMIO / a host variable): osVirtualToPhysical stubbed and
        # logged with its argument makes it visible on both sides
        for va, ln in ((0x80200000, 0x2000), (0x80201800, 0x0800), (0x80123456, 0x0AAA)):
            case('ai_next', dm, [va, ln], pokes=[(0x8002C3C0, 1, flag)], stubs=['8000D5C0:00200000/1'],
                 note='flag %X buffer %X + %X, osVirtualToPhysical logged' % (flag, va, ln))

# ---- pad read -----------------------------------------------------------------
PQ = 0x80035458
qmsgs = [(PQ + 8, 4, 3), (PQ + 0xC, 4, 0), (0x80150F18, 4, 0x80150F58), (0x80150F1C, 4, 0x80150F58), (0x80150F20, 4, 0x80150F58),
         (0x80150F58, 2, 5), (PQ + 0, 4, 0x8002C3D0), (PQ + 4, 4, 0x8002C3D0)]
lockq = [(0x801497D0 + 8, 4, 1), (0x801497D0 + 0, 4, 0x8002C3D0), (0x801497D0 + 4, 4, 0x8002C3D0)]
for dm in FE + RACE:
    for cnt in (0, 29):
        case('pad_read', dm, pokes=qmsgs + lockq + [(0x80111964, 1, cnt), (0x8011194C, 1, 1)],
             stubs=[SEND, '80009730:0/1', '800A43FC', '800097D0:0/1', '800E7134'], note='retry count %d' % cnt)
case('pad_read', 'c1', pokes=qmsgs + lockq + [(0x80111964, 1, 0), (0x8011194C, 1, 1)], stubs=[SEND, '800097D0:FFFFFFFF'], note='read start fails')
case('pad_read', 'c1', pokes=qmsgs + [(0x80111964, 1, 0), (0x8011194C, 1, 0)], stubs=[SEND, '80006A00', '80007270:0/3', '800097D0:FFFFFFFF'],
     note='first use: lock created')
for st_err, pad_err, conn in itertools.product((0, 8), (0, 8), (0, 1)):
    pk = qmsgs + lockq + [(0x80111964, 1, 0), (0x8011194C, 1, 1), (0x80149443, 1, st_err), (0x80156CF0, 1, conn),
                          (0x80037AA2, 1, 0x04 | (0x80 if pad_err else 0)), (0x80037AA4, 4, 0x9030057F)]
    case('pad_read', 'c1', pokes=pk, stubs=[SEND, '800097D0:0', '800E7134'], note='status err %X pad err %X connected %d' % (st_err, pad_err, conn))

# references/boot-and-threads.md audit: four distinct controllers (the per-controller strides), stale record words
# (+4 buttons, +10..13), a status error on a pad whose data is fine (its stick is zeroed), a
# status errno with only bit 0 set (the & 8 test)
def pads(errs, sterr, stale=True):
    pk = qmsgs + lockq + [(0x80111964, 1, 0), (0x8011194C, 1, 1)]
    for k in range(4):
        pk += [(0x80037AA2 + 8 * k, 1, 0x04 | errs[k]), (0x80037AA4 + 8 * k, 4, [0x9030057F, 0x0C11F905, 0x2000407F, 0x0003C0C0][k]),
               (0x80149440 + 4 * k, 2, 5), (0x80149442 + 4 * k, 1, 0), (0x80149443 + 4 * k, 1, sterr[k]), (0x80156CF0 + 16 * k, 1, k & 1)]
        if stale:
            pk += [(0x80156CF4 + 16 * k, 4, 0xFFFF0000 | k), (0x80156CFA + 16 * k, 4, 0xA5A5A5A5)]
    return pk
for errs, sterr, note in [((0, 0, 0, 0), (0, 0, 0, 0), 'four pads'), ((0, 0x80, 0, 0x80), (0, 0, 8, 0), 'pad errors 2/4, status error 3'),
                          ((0, 0, 0, 0), (1, 0, 9, 8), 'status errno 1 / 9 / 8'), ((0x40, 0, 0x80, 0), (0, 8, 0, 0), 'pad err 1/3, status err 2')]:
    case('pad_read', 'c1', pokes=pads(errs, sterr), stubs=[SEND, '800097D0:0', '800E7134'], note=note + ', stale records')

# ---- resource request ---------------------------------------------------------
RS = [SEND, '80007270:0/3', '800965BC/1', '8009731C:5555/1', '800972C4/1', '80097164']
for reload, found, touch, kind, asy in itertools.product((0, 1), ('FFFFFFFF', '3'), (0, 1), (0, 1), (0, 1)):
    pk = [(0x80156D38 + 3 * 20 + 3, 1, touch), (0x80156D38 + 0xC, 4, 0)]
    case('res_request', 'c1', [17, reload, asy, kind, 0x80150000], pokes=pk,
         stubs=RS + ['80097694:%s/2' % found, '800974EC:807F0400/2', '80097470:807F0500/2'],
         note='reload %d found %s touch %d kind %d async %d' % (reload, found, touch, kind, asy))
case('res_request', 'rdram_race', [40, 1, 0, 0, 0x80150000], pokes=[(0x80156D38 + 0xC, 4, 0x80400000), (0x80156D38 + 0x14 + 0xC, 4, 0)],
     stubs=RS + ['80097470:807F0500'], note='slot 0 busy -> slot 1')

case('res_request', 'c1', [17, 0, 0, 0, 0x80150000], pokes=[(0x80156D38 + 0xC, 4, 0), (0x801569AC, 4, 0x5A5A5A5A)],
     stubs=RS + ['80097694:FFFFFFFF/2', '800974EC:807F0400/2', '80097470:807F0500/2'], note='stale last-slot word')
case('game_loop', 'rdram_race', pokes=[(0x801174B4, 4, 0x200000), (0x801174B8, 4, 0x200000), (0x801170FC, 4, 0x01000000), (0x801146EC, 1, 1),
                                        (0x8002EB70, 2, 0)], stubs=GL, note='run word high byte only')
case('game_loop', 'c1', pokes=[(0x801146EC, 1, 0), (0x80142AFC, 4, 0x01020304), (0x8002EB70, 2, 0)], stubs=GL, note='first pass, stale frame counter')
for dm in ['c1', 'rdram_race']:
    case('tick_start', dm, stubs=['800071D0:1'])
    case('tick_start', dm, pokes=[(0x8002EB94, 4, 0x12345678)], stubs=['800071D0:1/1'], note='stale frame time')
    case('time_enable', dm)
    case('time_disable', dm, pokes=[(0x8002AFB0, 4, 1)])
    for f in ('40400000', '3F000000', 'C0000000'):
        case('deadline_set', dm, ['f:' + f], note='seconds %s' % f)
        case('deadline_add', dm, ['f:' + f], note='seconds %s' % f)
    # batch 13: designed clock state (now 0x8002EB64, fields/s 0x8002AFB4, stale deadline / start)
    for now, fps in ((0x1234, '42700000'), (0x7FFF0000, '42480000')):
        pk = [(0x8002EB64, 4, now), (0x8002AFB4, 4, int(fps, 16)), (0x8002EB9C, 4, 0x0BADF00D), (0x8002EBA0, 4, 0x0BADBEEF), (0x8002AFB0, 4, 0)]
        case('deadline_set', dm, ['f:40A00000'], pokes=pk, note='now %X fields/s %s' % (now, fps))
        case('deadline_add', dm, ['f:40A00000'], pokes=pk, note='deadline %X fields/s %s' % (0x0BADF00D, fps))
        case('time_enable', dm, pokes=pk, note='flag 0 -> 1')
        case('time_disable', dm, pokes=pk[:4] + [(0x8002AFB0, 4, 0x12345678)], note='flag word 0x12345678 -> 0')

# ---- VI mode --------------------------------------------------------------------
for dm in ['c1', 'rdram_race', 'a1']:
    for cur in (0x8002EC00, 0x8002EC50):
        case('mode_build', dm, pokes=[(0x8002B014, 4, cur)], stubs=['800071D0:1', '80007CA0'], note='current buffer %X' % cur)
    case('mode_build', dm, pokes=[(0x8002EBFC, 4, 0)], note='no base mode')
for idx in (0, 2, 14, 28):
    case('mode_build', 'c1', pokes=[(0x8002EBFC, 4, 0x8002B1B0 + 0x50 * idx), (0x8002B014, 4, 0x8002EC00)], stubs=['800071D0:1', '80007CA0'],
         note='base mode %d' % idx)
for tv, mode, bufset, w, h in itertools.product((0, 1), (0, 2), (0, 1), (320, 256), (240, 224)):
    pk = [(0x8002B014, 4, 0x8002EC00 if bufset else 0), (0x8002ECAC, 2, 320), (0x8002ECAE, 2, 240)]
    case('viewport', 'c1', [tv, mode, w, h], pokes=pk, stubs=['800071D0:1', '80007CA0'], note='tv %d mode %d buf %d %dx%d' % (tv, mode, bufset, w, h))

# ---- graphics start-up ------------------------------------------------------------
# heap_alloc's three blocks (the sources, the priority nodes, the third table) at three designed addresses apart (one block for all three would overlay
# three record types: the native records of each are the model's at its own place)
GI = ['800C8918', '800A5D34/3', '80006F30/6', '80007080/1', '80097470:807F0400|807F2800|807F3000/2', '800962D4/2', '800C84FC/5', SEND]
for inited, same, lock in itertools.product((0, 1), (0, 1), (0, 1)):
    pk = [(0x8011023C, 1, inited), (0x80146200, 4, 16 if same else 3), (0x80149410, 4, 16 if same else 3), (0x80110274, 1, lock)]
    case('gfx_init', 'c1', [32, 16, 16, 5, 64, 'f:3F800000', 'f:43480000', 0], pokes=pk, stubs=GI,
         note='inited %d same %d lock %d' % (inited, same, lock))
for a1, s4 in [(8, 0), (40, 0), (16, 100)]:
    case('gfx_init', 'c1', [8, a1, 8, 0, s4, 'f:3F800000', 'f:43480000', 0], pokes=[(0x8011023C, 1, 0)], stubs=GI, note='a1 %d s4 %d' % (a1, s4))

# ---- libultra controller ----------------------------------------------------------
for dm in ['c1', 'rdram_race']:
    for n in (4, 1, 0):
        case('pack_request', dm, [0xFF], pokes=[(0x80037AE1, 1, n)], note='%d controllers' % n)
        case('pack_read', dm, pokes=[(0x80037AE1, 1, n)], note='%d controllers' % n)
for err in (0, 0x80, 0x40):
    for n in (4, 2):
        pk = [(0x80037AE1, 1, n), (0x80037AA2, 1, 3 | err), (0x80037AA4, 4, 0x05000200), (0x80037AAA, 1, 3), (0x80037AAC, 4, 0x05000100)]
        case('get_init', 'c1', [0x807F0700, 0x807F0710], pokes=pk, note='err %X n %d' % (err, n))
        pk = [(0x80037AE1, 1, n), (0x80037AA2, 1, 4 | err), (0x80037AA4, 4, 0x9030057F), (0x80037AAA, 1, 4), (0x80037AAC, 4, 0x1000F010)]
        case('get_read', 'c1', [0x807F0720], pokes=pk, note='err %X n %d' % (err, n))
        case('get_query', 'c1', [0x807F0710], pokes=[(0x80037AE1, 1, n), (0x80037AA2, 1, 3 | err)], note='err %X n %d' % (err, n))
for last in (0, 1, 2):
    case('start_read', 'c1', [0x80035458], pokes=[(0x80037AE0, 1, last), (0x8002C4B0, 4, 1)], stubs=['8000E4B0:0', '80007270:0/3', SEND], note='last cmd %d' % last)
    case('start_query', 'c1', [0x80035458], pokes=[(0x80037AE0, 1, last), (0x8002C4B0, 4, 1)], stubs=['8000E4B0:0', '80007270:0/3', SEND], note='last cmd %d' % last)
for made in (0, 1):
    case('si_get', 'c1', pokes=[(0x8002C4B0, 4, made)], stubs=['80007270:0/3', SEND], note='queue created %d' % made)
case('si_create', 'c1', stubs=[SEND])
case('si_create', 'c1', pokes=[(0x8002C4B0, 4, 0)], note='ROM osSendMesg on the new queue')
case('si_rel', 'c1', stubs=[SEND])
case('si_rel', 'c1', pokes=[(0x80037C98 + 8, 4, 0), (0x80037C98, 4, 0x8002C3D0)], note='ROM osSendMesg, no waiter')

# ---- timers ---------------------------------------------------------------------
HEAD = 0x80037C30


def tlist(timers):
    """timers: [(addr, value, interval)] linked after the list head"""
    pk = []
    chain = [HEAD] + [t[0] for t in timers]
    for i, a in enumerate(chain):
        nxt = chain[(i + 1) % len(chain)]
        prv = chain[i - 1]
        pk += [(a + 0, 4, nxt), (a + 4, 4, prv)]
    for a, v, iv in timers:
        pk += [(a + 0x10, 4, v >> 32), (a + 0x14, 4, v & 0xFFFFFFFF), (a + 8, 4, iv >> 32), (a + 0xC, 4, iv & 0xFFFFFFFF),
               (a + 0x18, 4, MQ), (a + 0x1C, 4, 0x77)]
    return pk


TA, TB, TC = 0x807F0A00, 0x807F0A40, 0x807F0A80
for lst, val in [([], 0x1000), ([(TA, 0x800, 0)], 0x1000), ([(TA, 0x2000, 0)], 0x1000), ([(TA, 0x800, 0), (TB, 0x400, 0)], 0x1000),
                 ([(TA, 0x1000, 0)], 0x1000), ([(TA, 0x1_00000000, 0)], 0x2_00000000), ([(TA, 5, 0)], 0x1_00000000)]:
    pk = tlist(lst) + [(TC + 0x10, 4, val >> 32), (TC + 0x14, 4, val & 0xFFFFFFFF)]
    case('insert_timer', 'c1', [TC], pokes=pk, note='list %d, value %X' % (len(lst), val))
for lst, cd, iv in [([], 0x1000, 0), ([], 0, 0x2000), ([(TA, 0x800, 0)], 0x1000, 0), ([(TA, 0x2000, 0)], 0x1000, 0)]:
    case('set_timer', 'c1', [TC, 0, cd >> 32, cd & 0xFFFFFFFF, iv >> 32, iv & 0xFFFFFFFF, MQ, 0x99], pokes=tlist(lst),
         stubs=['8000C294/2'], note='list %d countdown %X interval %X' % (len(lst), cd, iv))
for lst, cnt, tc in [([], 100, 0), ([(TA, 0x800, 0)], 0x1000, 0x400), ([(TA, 0x800, 0)], 0x500, 0x400),
                     ([(TA, 0x800, 0), (TB, 0x10, 0x100)], 0x2000, 0), ([(TA, 0x800, 0x300)], 0x2000, 0), ([(TA, 0x1_00000000, 0)], 0x2000, 0)]:
    pk = tlist(lst) + [(0x80037C60, 4, tc)]
    case('timer_int', 'c1', pokes=pk, stubs=['8000C970:%X' % cnt, '8000FB90/1', SEND], note='list %d count %X base %X' % (len(lst), cnt, tc))

# ---- front end: start-up screen (image A resident) -------------------------------------
FS = ['800A4508/1', '800A377C/2', '800A3508:5/1', '800B5570/1', '800B37E8:1234/4', '800B358C/1']
for dm in ['s_before', 'c1', 'a1', 'fr_900', 'menu_dl_main']:
    case('fe_startup', dm, stubs=FS, note='real state')
for first, held, marked in itertools.product((0, 1), (0, 1), (0, 1)):
    pk = [(0x80149794, 1, first), (0x80156978, 4, held), (0x80156984, 4, 0), (0x801497C4, 1, marked), (0x803B42D0, 1, 1)]
    case('fe_startup', 's_before', pokes=pk, stubs=FS, note='first-done %d held %d marked %d' % (first, held, marked))
for started, passed, left, pad in itertools.product((0, 1), (0, 1), (0, 1), (0, 1)):
    pk = [(0x80149794, 1, 1), (0x803B42D0, 1, started), (0x803B42CC, 4, 0x99 if started else 0), (0x8002EB64, 4, 100),
          (0x8002EB9C, 4, 90 if passed else 200), (0x80149414, 1, left), (0x8015694C, 4, 2 if pad else 0x10)]
    case('fe_startup', 's_before', pokes=pk, stubs=FS, note='started %d passed %d left %d pad %d' % (started, passed, left, pad))
for i, p in enumerate((0x8015697C, 0x80156980, 0x80156984)):
    case('fe_startup', 's_before', pokes=[(0x80149794, 1, 0), (0x80156978, 4, 0), (0x8015697C, 4, 0), (0x80156980, 4, 0), (0x80156984, 4, 0), (p, 4, 1)],
         stubs=FS, note='pad %d held' % (i + 2))


# ---- coverage additions (branch outcomes the real states do not reach) -----------
case('on_retrace', 'c1', [SC], pokes=[(0x8002AFA4, 4, 0x80200000), (0x8002AFA8, 4, 10), (SC + 0x27C, 4, 10)], stubs=[SEND, '80007590'],
     note='swap pending, last swap one frame ago')
case('task_complete', 'c1', [SC, T0], pokes=task(T0, 0, 0, typ=2, mq=0), stubs=[SEND], note='no reply queue')
for typ, audio in [(3, 0), (2, 1)]:
    case('append_list', 'c1', [SC, T0], pokes=task(T0, 0, 1, typ=typ) + [(SC + 0x26C, 4, 0), (SC + 0x270, 4, 0), (SC + 0x280, 4, audio)],
         note='type %d doAudio %d' % (typ, audio))
case('exec', 'c1', [SC, T0, T1], pokes=task(T0, 0, 3, typ=1) + task(T1, 0, 3, typ=1) + [(SC + 0x274, 4, T2), (T1 + 0x38, 4, 0)],
     stubs=stub_exec, note='RSP busy marker, dp without output buffer')
case('exec', 'c1', [SC, 0, T1], pokes=task(T1, 0, 3, typ=1), stubs=HW_SP[:2] + ['80007B00:1/1'] + HW_SP[3:], note='DP busy')
for audio, aud, rsp in [(1, 0, T0), (1, T1, 0)]:
    case('main_cmd', 'c1', [SC], pokes=sc_lists(gfx=0, aud=aud, rsp=rsp, rdp=T0, audio=audio) + task(T0, 0, 3, typ=1) + task(T1, typ=2),
         stubs=['80007270:FFFFFFFF/3', '80007B80'] + HW_SP + ['80007790:1', '800077D0:1', '800073B0:0'], note='doAudio %d audio head %X rsp %X' % (audio, aud, rsp))
q = SC + 0x78
case('main_cmd', 'c1', [SC], pokes=[(q + 0, 4, 0x8002C3D0), (q + 4, 4, 0x8002C3D0), (q + 8, 4, 2), (q + 0xC, 4, 0), (q + 0x10, 4, 8),
                                    (q + 0x14, 4, SC + 0x90), (SC + 0x90, 4, T0), (SC + 0x94, 4, T1)] + task(T0, 0, 3, typ=1) + task(T1, 0, 0, typ=2)
     + sc_lists(rsp=T2, rdp=T2, audio=0), stubs=HW_SP + ['80007790:1', '800077D0:1'], note='two commands queued')
for gfl, gst, av in [(0, 0, 3), (3, 0x21, 3), (3, 0, 3), (6, 1, 1), (2, 2, 2)]:
    pk = task(T0, gst, gfl, typ=1, nxt=T2) + task(T2, 0, 3, typ=1) + sc_lists(gfx=T0, aud=0, gtail=T2, audio=0) + [(0x8002AFA4, 4, 0)]
    case('schedule', 'c1', [SC, SPP, DPP, av], pokes=pk, stubs=['80007790:1', '800077D0:1'], note='gfx list of 2, flags %X state %X avail %d' % (gfl, gst, av))
case('vi_mode_tick', 'c1', pokes=[(0x8002B010, 2, 1), (0x8002B014, 4, 0x807F0B00), (0x807F0B2C, 4, 0x1234), (0x807F0B04, 4, 0x3000), (0x8002EBFC, 4, 0x8002B1B0)],
     note='new mode with another hsync')
# batch 13: the three VI calls stubbed and logged with their argument (osViBlack(0) on an
# unblanked VI and osViSetSpecialFeatures leave no RDRAM difference when they really run), the hsync compare
# masked to 16 bits (equal low half / different bit 16), the two mode pointers' +0x2C (not -0x2C), and a
# countdown whose low byte is 0 (the s16 at 0x8002B010, not the bytes from 0x8002B011)
VIS = ['80006DA0/1', '80006D40/1', '80007D20/1']
MA, MB_ = 0x807F0B00, 0x807F0C00
for dm in ('c1', 'a1'):
    for ha, hb, note in [(0x00011234, 0x00001234, 'hsync low 16 equal, bit 16 differs -> black'),
                         (0x00005678, 0x00005679, 'hsync low 16 differ -> no black'),
                         (0x0000ABCD, 0x0000ABCD, 'hsync equal, words at -0x2C differ')]:
        case('vi_mode_tick', dm, pokes=[(0x8002B010, 2, 1), (0x8002B014, 4, MA), (0x8002EBFC, 4, MB_), (MA + 0x2C, 4, ha), (MB_ + 0x2C, 4, hb),
                                        (MA - 0x2C, 4, 0x1111), (MB_ - 0x2C, 4, 0x2222), (MA + 0x30, 4, 0x3333), (MB_ + 0x30, 4, 0x4444)],
             stubs=VIS, note=note)
    case('vi_mode_tick', dm, pokes=[(0x8002B010, 2, 0x100), (0x8002B012, 2, 0), (0x8002B014, 4, MA), (0x8002EBFC, 4, MB_)], stubs=VIS,
         note='countdown 0x100 (low byte 0) -> 0xFF, no call')
    case('vi_mode_tick', dm, pokes=[(0x8002B010, 2, 2), (0x8002B014, 4, MA), (0x8002EBFC, 4, MB_)], stubs=VIS, note='countdown 2 -> 1, no call')
    case('vi_mode_tick', dm, pokes=[(0x8002B010, 2, 0), (0x8002B014, 4, MA), (0x8002EBFC, 4, MB_)], stubs=VIS, note='countdown 0, no call')
case('exec', 'c1', [SC, T0, T0], pokes=task(T0, 0, 3, typ=1) + [(SC + 0x274, 4, 0)], stubs=stub_exec, note='RSP idle')
pk = task(T0, 0x10, 3, typ=1) + sc_lists(gfx=T1, aud=0, gtail=T1, rsp=T0, rdp=0, audio=0) + task(T1, 0, 3, typ=1)
case('handle_rsp', 'c1', [SC], pokes=pk, stubs=[SEND, '80007730:1/1', '80007590', '80007790:1', '800077D0:1', '800073B0:0'] + HW_SP[:4], note='yielded onto a non-empty gfx list')
case('insert_timer', 'c1', [TC], pokes=tlist([(TA, 0x100, 0), (TB, 0x80000000, 0)]) + [(TC + 0x10, 4, 2), (TC + 0x14, 4, 0)], note='second timer hi word smaller')
QQ = [(0x80150F1C, 4, 0x80150F60), (0x80150F60, 2, 7)]
case('pad_read', 'c1', pokes=qmsgs + QQ + lockq + [(PQ + 8, 4, 4), (0x80150F24, 4, 0x80150F58), (0x80150F18, 4, 0x80150F58), (0x80111964, 1, 29), (0x8011194C, 1, 1)],
     stubs=[SEND, '80009730:0/1', '800A43FC', '800097D0:0/1', '800E7134'], note='query: a non-SI message first')
for off, val, note in [(0x20, 0x80000000, 'base hsync bit 31'), (0x3C, 0x123, 'base field pitch differs'), (4, 0x3040, 'dither filter bit')]:
    for b in (0x8002B1B0,):
        case('mode_build', 'c1', pokes=[(0x8002EBFC, 4, b), (0x8002B014, 4, 0x8002EC50), (b + off, 4, val)], stubs=['800071D0:1', '80007CA0'], note=note)
case('mode_build', 'c1', pokes=[(0x8002ECAC, 2, 0xFF00), (0x8002ECAE, 2, 0xFF00), (0x8002B014, 4, 0x8002EC50)], stubs=['800071D0:1', '80007CA0'],
     note='negative width/height -> u32 conversion of a negative value = 0xFFFFFFFF')
case('gfx_init', 'c1', [32, 16, 16, 5, 64, 'f:3F800000', 'f:43480000', 0], pokes=[(0x8011023C, 1, 1), (0x80146200, 4, 16), (0x80149410, 4, 3)],
     stubs=GI, note='same count, other size -> re-init')
case('gfx_init', 'c1', [0, 0, 0, 0, 0, 'f:3F800000', 'f:43480000', 0], pokes=[(0x8011023C, 1, 0)], stubs=GI, note='zero pools')
case('get_init', 'c1', [0x807F0700, 0x807F0710], pokes=[(0x80037AE1, 1, 0)], note='no controllers')
case('get_read', 'c1', [0x807F0720], pokes=[(0x80037AE1, 1, 0)], note='no controllers')
for lst, val in [([(TA, 0x2_00000000, 0)], 0x1_00000000), ([(TA, 0x1_00000000, 0), (TB, 0x2_00000000, 0)], 0x2_00000000),
                 ([(TA, 0x100, 0), (TB, 0x1_00000000, 0)], 0x1_00000200), ([(TA, 0x100, 0), (TB, 0x200, 0)], 0x300),
                 ([(TA, 0x100, 0), (TB, 0x1_00000000, 0)], 0x2_00000000)]:
    case('insert_timer', 'c1', [TC], pokes=tlist(lst) + [(TC + 0x10, 4, val >> 32), (TC + 0x14, 4, val & 0xFFFFFFFF)], note='hi words, list %d value %X' % (len(lst), val))
case('set_timer', 'c1', [TC, 0, 1, 0, 0, 0, MQ, 0x99], pokes=tlist([]), stubs=['8000C294/2'], note='countdown hi word only')
case('timer_int', 'c1', pokes=tlist([(TA, 0x800, 0)]) + [(TA + 0x18, 4, 0), (0x80037C60, 4, 0)], stubs=['8000C970:2000', '8000FB90/1', SEND], note='no message queue')
case('timer_int', 'c1', pokes=tlist([(TA, 0x800, 0x1_00000000)]) + [(0x80037C60, 4, 0)], stubs=['8000C970:2000', '8000FB90/1', SEND], note='interval hi word')

# ---- front end: text callbacks, title, after-title (image A resident) ---------------
DRAW = ['800B65B4/0f', '800B42F0/1', '800B41C0/1', '800ED764/1', '800B669C/2', '800B74A0/1', '800BE078/6', '800BE9E8/5', '800B71D4/3', '800A3508:3/1']
for dm in ['s_before', 'c1', 'a1', 'fr_900']:
    for held, ver in [(0, 0), (0x3C000, 0), (0x3C000, 1), (1, 1)]:
        case('fe_start_text', dm, [0x80400000], pokes=[(0x80156978, 4, held), (0x80156994, 1, ver)], stubs=DRAW, note='pad %X flag %d' % (held, ver))
    for n, tg in [(0, 0), (1, 0), (2, 1), (1, 1)]:
        case('fe_pak_check_text', dm, [0x80400000], pokes=[(0x803B83A0, 1, n), (0x803B839C, 1, tg)], stubs=DRAW + ['800B3F50:2'], note='usable %d toggle %d' % (n, tg))
    for alt in (0, 1):
        case('fe_after_text', dm, [0x80400000], pokes=[(0x801613E8, 1, alt)], stubs=DRAW, note='variant %d' % alt)
TS = ['800A35F8:0/1', '80094FC4:0/1', '800A35BC:5/1', '800A3508:3/1', '800B37E8:4567/4', '800C9158/2', '800C84C0/2', '800B5F4C/1', '800B5FC4/1', '800B358C/1', '800B5570/1']
for dm in ['s_before', 'c1', 'fr_900']:
    case('fe_title', dm, stubs=TS + ['800A1A3C:1', '800A3518:0'], note='real state')
for music, block, conn, usable, leave3518, first, btn, tg in [
        (0, 0, 1, 1, 0, 0, 0, 0), (1, 0, 1, 1, 0, 1, 0x400, 0), (1, 0, 1, 1, 0, 1, 0x800, 1), (1, 0, 1, 1, 0, 1, 1, 0),
        (1, 0, 1, 1, 0, 1, 2, 1), (1, 1, 1, 1, 0, 1, 0, 0), (1, 0, 0, 1, 0, 1, 0, 0), (1, 0, 1, 0, 0, 1, 0, 0),
        (1, 0, 1, 0, 0, 0, 1, 0), (1, 0, 1, 1, 1, 1, 0, 0), (0, 0, 1, 0, 0, 1, 0, 1)]:
    pk = [(0x803B83C8, 4, 0x55 if music else 0), (0x8012E6E0, 4, block), (0x80156CF0, 1, 0), (0x80156D00, 1, 0), (0x80156D10, 1, conn),
          (0x80156D20, 1, 0), (0x80116DB4, 1, first), (0x8015694C, 4, btn), (0x803B839C, 1, tg)]
    st = TS + ['800A1A3C:%d' % usable, '800A3518:%d' % leave3518]
    case('fe_title', 's_before', pokes=pk, stubs=st, note='music %d block %d conn %d usable %d leave %d first %d btn %X toggle %d' %
         (music, block, conn, usable, leave3518, first, btn, tg))
case('fe_title', 's_before', pokes=[(0x803B83C8, 4, 0x55), (0x8012E6E0, 4, 0), (0x80156CF0, 1, 1)],
     stubs=['800A1A3C:1', '800A35F8:1', '80094FC4:0', '800A35BC:5', '800A3508:3', '800A3518:0'] + TS[4:], note='controller busy (0x800A35F8)')
case('fe_title', 's_before', pokes=[(0x803B83C8, 4, 0x55), (0x8012E6E0, 4, 0), (0x80156CF0, 1, 1)],
     stubs=['800A1A3C:1', '800A35F8:0', '80094FC4:1', '800A35BC:5', '800A3508:3', '800A3518:0'] + TS[4:], note='controller busy (0x80094FC4)')
case('fe_title', 's_before', pokes=[(0x803B83C8, 4, 0x55), (0x8012E6E0, 4, 0), (0x80156CF0, 1, 1)],
     stubs=['800A1A3C:1', '800A35F8:0', '80094FC4:0', '800A35BC:1', '800A3508:3', '800A3518:1'] + TS[4:], note='count below 0x810 value')
AS = ['800B5570/1', '800B37E8:4567/4', '800B6138', '800B358C/1', '80092360/4']
case('fe_title', 's_before', pokes=[(0x803B83C8, 4, 0), (0x8012E6E0, 4, 1)], stubs=TS + ['800A1A3C:1', '800A3518:0'], note='blocked, no music')
for btn, passed in [(1, 0), (0, 1)]:
    case('fe_after', 'c1', pokes=[(0x801174BC, 4, 1), (0x801174B4, 4, 1), (0x803B6AE4, 4, 0), (0x8015694C, 4, btn), (0x8002EB64, 4, 100),
                                   (0x8002EB9C, 4, 90 if passed else 200)], stubs=['800B5570', '800B37E8:0', '800B6138', '800B358C', '80092360'],
         note='music did not start, btn %d passed %d' % (btn, passed))
for dm in ['c1', 's_before']:
    case('fe_after', dm, stubs=AS, note='real state')
for prev, cur, started, f1, f2, btn, passed, cnt, mark in [
        (2, 3, 0, 0, 0, 0, 0, 0, 0), (2, 2, 0, 1, 1, 0, 0, 0, -1), (1, 1, 0, 1, 0, 0, 0, 1, 7), (1, 1, 1, 0, 0, 1, 0, 2, -1),
        (1, 1, 1, 0, 0, 1, 0, 0, 3), (1, 1, 1, 0, 0, 0, 1, 2, -1), (1, 1, 1, 0, 0, 0, 0, 2, -1), (1, 1, 0, 0, 1, 1, 1, 3, -1)]:
    pk = [(0x801174BC, 4, prev), (0x801174B4, 4, cur), (0x803B6AE4, 4, started), (0x803B6AE8, 4, 0x66 if started else 0),
          (0x801461F8, 1, f1), (0x80157244, 1, f2), (0x8015694C, 4, btn), (0x8002EB64, 4, 100), (0x8002EB9C, 4, 90 if passed else 200),
          (0x80149774, 1, cnt), (0x803B6AEC, 4, mark & 0xFFFFFFFF)]
    case('fe_after', 'c1', pokes=pk, stubs=AS, note='prev %d cur %d started %d flags %d%d btn %X passed %d visits %d mark %d' %
         (prev, cur, started, f1, f2, btn, passed, cnt, mark))

# ---- front end: main menu (state 0x10) -----------------------------------------------
for dm in ['c1', 'menu_dl_main', 'fr_900']:
    for row in range(10):
        case('fe_row', dm, [row], note='row %d' % row)
for row, en, held, special in [(7, 1, 0x100, 0), (7, 1, 0, 0), (6, 0, 0, 1), (6, 1, 0, 0), (3, 0, 0, 0)]:
    case('fe_row', 'c1', [row], pokes=[(0x803B65E4 + row, 1, en), (0x80156944, 4, held), (0x801164A1, 1, special)], note='row %d en %d held %X 64A1 %d' % (row, en, held, special))
SEQ = 0x807F0C00
def seqtab(n, steps):
    pk = [(SEQ, 1, n)]
    for i, (hold, press) in enumerate(steps):
        pk += [(SEQ + 4 + 4 * i, 4, hold), (SEQ + 0x54 + 4 * i, 4, press)]
    return pk
for tab, pos, dl, now, pressed, held, note in [
        (0, 0, 0, 0, 0, 0, 'no table'), (1, 0, 0, 0, 0x10, 0, 'first step pressed'), (1, 1, 0x40000000, 0x3F800000, 0x20, 0, 'second step in time, last'),
        (1, 1, 0x3F800000, 0x40000000, 0x20, 0, 'window over -> restart'), (1, 0, 0, 0, 0x40, 0, 'wrong button'), (1, 0, 0, 0, 0x10, 0x200, 'extra held'),
        (1, 0, 0, 0, 0, 0, 'nothing'), (1, 2, 0x40000000, 0x3F800000, 0x30, 0x8, 'held step'), (1, 2, 0x40000000, 0x3F800000, 0x30, 0, 'held step not held')]:
    pk = [(0x803B4278, 4, SEQ if tab else 0), (0x803B4280, 4, pos), (0x803B427C, 4, dl), (0x8002EB90, 4, now), (0x8015694C, 4, pressed), (0x80156944, 4, held)]
    pk += seqtab(2 if pos < 2 else 3, [(0, 0x10), (0, 0x20), (0x8, 0x30)])
    case('fe_seq', 'c1', pokes=pk, note=note)
MS = ['8038FFD8', '8038F79C', '800B5FC4/1', '800B5F88/1', '800B5F4C/1', '800B358C/1', '800B557C', '80090254/1', '800B5570/1',
      '800C87F4', '800C878C', '800EE7AC', '800C92DC/0f', '800C9194/2', '8038F648:0']
for dm in ['menu_dl_main', 'c1']:
    case('fe_menu', dm, pokes=[(0x801174BC, 4, 1), (0x801174B4, 4, 0x10)], stubs=MS, note='real state')
for prev, cur, bits, spd in [(2, 3, 0, 5), (0x40000, 3, 0, 5), (2, 3, 0, 0x20), (2, 2, 0, 5)]:
    case('fe_menu', 'c1', pokes=[(0x801174BC, 4, prev | bits), (0x801174B4, 4, cur), (0x80146116, 1, spd), (0x80146114, 1, 7), (0x80157244, 1, 1)],
         stubs=MS, note='entered from %X (cur %X) speed byte %X' % (prev, cur, spd))
for btn, row, conf, quit_, entered, npl, cnt in [
        (1, 3, 0, 0, 1, 2, 4), (2, 3, 0, 0, 1, 4, 1), (4, 3, 0, 0, 1, 1, 0), (0x1000, 0, 0, 0, 1, 2, 1), (0x1000, 0, 0, 0, 1, 2, 2),
        (0x2000, 0, 0, 0, 1, 2, 2), (0x2000, 0, 0, 0, 1, 2, 1), (0x1000, 3, 0, 0, 1, 2, 1), (0x2000, 3, 0, 0, 1, 2, 1), (0x400, 0, 0, 0, 1, 4, 1),
        (0x400, 4, 0, 0, 1, 4, 1), (0x800, 9, 0, 0, 1, 4, 1), (0x800, 2, 0, 0, 1, 4, 1), (0, 2, 0, 1, 1, 4, 1), (0, 2, 0, 0, 0, 4, 1)] + \
        [(0, r, 1, 0, 1, 4, 1) for r in range(10)] + [(0, 3, 2, 0, 1, 4, 1), (0, 3, 3, 0, 1, 4, 1), (0, 12, 1, 0, 1, 4, 1),
         (0x400, 6, 0, 0, 1, 4, 1), (0x800, 4, 0, 0, 1, 4, 1), (0, 8, 0, 0, 1, 0, 2), (0, 5, 0, 0, 1, 4, 1)]:
    pk = [(0x801174BC, 4, 1), (0x801174B4, 4, 0x10), (0x8015694C, 4, btn), (0x803B6A68, 4, row), (0x803B6A70, 4, conf), (0x80157244, 1, quit_),
          (0x803B65DC, 1, entered), (0x8014A108, 2, cnt), (0x803B65E0, 4, 0x77), (0x801164A1, 1, 0)]
    pk += [(0x80156CF0 + 0x10 * i, 1, 1 if i < npl else 0) for i in range(4)]
    pk += [(0x803B65E4 + i, 1, 0 if i in (5, 8) else 1) for i in range(10)]
    pk += [(0x803B6610 + 0x3C * i + 4, 4, 0xFFFFFFFF if i % 2 else 3 + i) for i in range(18)]
    case('fe_menu', 'c1', pokes=pk, stubs=MS, note='btn %X row %d confirm %d quit %d entered %d players %d count %d' % (btn, row, conf, quit_, entered, npl, cnt))
    if conf == 1 and row == 3:
        case('fe_menu', 'c1', pokes=pk + [(0x803B65E0, 4, 0), (0x801164A1, 1, 1)], stubs=MS, note='confirm, no menu sound, sequence done')
case('fe_menu', 'c1', pokes=[(0x801174BC, 4, 1), (0x801174B4, 4, 0x10), (0x8015694C, 4, 0), (0x803B6A68, 4, 9), (0x803B65E4 + 9, 1, 0),
                             (0x803B65E4, 1, 0), (0x803B65E5, 1, 1), (0x803B65DC, 1, 1)], stubs=MS, note='row 9 disabled -> wraps to 1')

# rows 6 / 7 confirmed (references/boot-and-threads.md audit): row 6 needs 0x801164A1, row 7 needs 0x80156944 & 0x100
for row, en6, held in [(6, 1, 0), (7, 0, 0x100), (6, 1, 0x100), (7, 1, 0x100)]:
    pk = [(0x801174BC, 4, 1), (0x801174B4, 4, 0x10), (0x8015694C, 4, 0), (0x803B6A68, 4, row), (0x803B6A70, 4, 1), (0x80157244, 1, 0),
          (0x803B65DC, 1, 1), (0x8014A108, 2, 1), (0x803B65E0, 4, 0x77), (0x801164A1, 1, en6), (0x80156944, 4, held)]
    pk += [(0x80156CF0 + 0x10 * i, 1, 1 if i < 2 else 0) for i in range(4)]
    pk += [(0x803B65E4 + i, 1, 1) for i in range(10)]
    pk += [(0x803B6610 + 0x3C * i + 4, 4, 0xFFFFFFFF if i % 3 else 7 + i) for i in range(18)]
    case('fe_menu', 'c1', pokes=pk, stubs=MS, note='confirm row %d (64A1 %d, held %X)' % (row, en6, held))

# ---- main menu enter 0x8038FFD8 / update 0x8038F79C (boot_menu.c) -------------------
F32 = lambda v: __import__('struct').unpack('>I', __import__('struct').pack('>f', v))[0]
ES = ['800C92DC/0f', '800C9194/2']          # the speed set-up sends messages (eret in mipsi)
for dm in ['menu_dl_main', 'fr_900']:
    case('fe_menu_enter', dm, stubs=ES, note='real state')
# c1 / a1 / s_before: the UI element pool of 0x800B37E8 is exhausted there (its
# allocator returns NULL and the ROM faults at 0x800B36BC): stubbed, logged
ES2 = ES + ['800B37E8:4567/4']
for dm in ['c1', 'a1', 's_before']:
    case('fe_menu_enter', dm, stubs=ES2, note='real state, element pool stubbed')
for spd, a1, hpat, ids in [(13, 0, 'all', (0, 1, 2)), (0x20, 1, 'odd', (1, 5, 0)), (3, 1, 'none', (2, 0, 1)), (12, 0, 'even', (5, 2, 0))]:
    pk = [(0x80146116, 1, spd), (0x80146114, 1, 7), (0x801164A1, 1, a1), (0x803B6A74, 4, 0x11223344), (0x80140BDC, 1, 2)]
    for i in range(18):
        neg = hpat == 'all' or (hpat == 'odd' and i % 2) or (hpat == 'even' and not i % 2)
        pk += [(0x803B6610 + 0x3C * i + 4, 4, 0xFFFFFFFF if neg else 0x20 + i), (0x803B6610 + 0x3C * i, 4, ids[i % 3])]
    for dm in ['c1', 'menu_dl_main']:
        case('fe_menu_enter', dm, pokes=pk, stubs=ES2, note='speed byte %X 64A1 %d handles %s ids %s' % (spd, a1, hpat, ids))

def upd(sel=0, rows=(1, 1, 1, 1, 1, 0, 0, 0, 0, 0), hl=None, snap=0, sc=1.0, dt=1 / 30.0, s1=180.0, s2=180.0, p1=75.0, p2=94.5,
        t1=75.0, t2=94.5, cnt=1, bar=3.0, setup=1, held=0, a1=0):
    pk = [(0x803B6A48, 4, setup), (0x803B6A4C, 4, snap), (0x803B6A68, 4, sel), (0x803B6A50, 4, F32(sc)), (0x8002EB94, 4, F32(dt)),
          (0x803BAC1C, 4, F32(s1)), (0x803BAC60, 4, F32(s2)), (0x803B6610 + 0x3F4, 4, F32(p1)), (0x803B6610 + 0x42C, 4, F32(p2)),
          (0x803B6A04, 4, F32(t1)), (0x803B6A3C, 4, F32(t2)), (0x8014A108, 2, cnt), (0x803B6610 + 0x3C8, 4, F32(bar)),
          (0x80156944, 4, held), (0x801164A1, 1, a1)]
    pk += [(0x803B65E4 + i, 1, rows[i]) for i in range(10)]
    if hl is not None:
        pk += [(0x803B6610 + 0x3C * i + 8, 4, F32(hl[i])) for i in range(10)]
    return pk
UP = [
    ('defaults', {}),
    ('not set up', dict(setup=0)),
    ('snap, sel 2', dict(sel=2, snap=1, hl=[0.5] * 10)),
    ('snap, sel 0 above level', dict(sel=0, snap=1, hl=[4.0, 2.0, -1.0, 0.0, 3.0, 0, 0, 0, 0, 0])),
    ('easing up / down', dict(sel=1, hl=[2.0, 1.0, 0.1, 0.0, 5.0, 0, 0, 0, 0, 0])),
    ('sel near level (overshoot)', dict(sel=3, hl=[0.0, 0.0, 0.0, 3.1, 0.01, 0, 0, 0, 0, 0], dt=0.5)),
    ('sel above level, rows 5..9 on', dict(sel=4, rows=(1,) * 10, held=0x100, a1=1, hl=[1.6, 1.5, 0.0, 0.0, 3.5, 2.0, 1.0, 0.3, 3.0, 9.0])),
    ('row 0 disabled', dict(sel=2, rows=(0, 1, 1, 1, 0, 0, 0, 0, 0, 0), hl=[1.0] * 10)),
    ('negative highlights', dict(sel=9, rows=(1,) * 10, held=0x100, a1=1, hl=[-1.0] * 10, sc=1.5)),
    ('bar wraps', dict(bar=12.5, dt=0.1)),
    ('marker far below (speed up, max clamp)', dict(t1=300.0, p1=0.0, t2=500.0, p2=10.0, s1=10.0, s2=10.0, cnt=4)),
    ('marker far above (speed up, min clamp)', dict(t1=-20.0, p1=0.0, t2=-30.0, p2=0.0, s1=10.0, s2=10.0, sc=2.0, cnt=2)),
    ('marker near (within a step)', dict(t1=75.5, p1=75.0, t2=94.0, p2=94.5, s1=100.0, s2=100.0)),
    ('marker moderate gap', dict(t1=100.0, p1=75.0, t2=70.0, p2=94.5, s1=50.0, s2=50.0, dt=0.01, cnt=3)),
    ('marker fast already', dict(t1=0.0, t2=0.0, s1=1000.0, s2=1000.0, sc=0.5)),
    ('speed between', dict(t1=200.0, p1=0.0, t2=-200.0, p2=0.0, s1=200.0, s2=600.0, sc=1.0)),
    ('speed raised within limits', dict(t1=25.0, s1=10.0, t2=44.5, s2=10.0)),
    ('speed raised to the minimum', dict(t1=70.0, s1=10.0, t2=84.5, s2=10.0)),
]
for note, kw in UP:
    for dm in ['menu_dl_main', 'fr_900']:
        case('fe_menu_update', dm, pokes=upd(**kw), note=note)
for dm in ['menu_dl_main', 'fr_900', 'c1', 'a1']:
    case('fe_menu_update', dm, note='real state')
# exact-equality edges (float compares), dead-looking stores made visible (x0, z
# copies, flags poked to other values), a setup word with only its high byte set
EQ = F32(1.5707963705062866)    # *(0x803B93C8) (pi/2): highlight == lit threshold
UP2 = [
    ('follow: step lands exactly on the target (+)', dict(t1=71.25, s1=60.0, dt=0.0625, t2=90.75, s2=60.0)),
    ('follow: step lands exactly on the target (-)', dict(t1=78.75, s1=60.0, dt=0.0625, t2=98.25, s2=60.0)),
    ('follow: speed equals gap * 6', dict(t1=71.25, s1=22.5, dt=0.0625, t2=90.75, s2=22.5)),
]
for note, kw in UP2:
    case('fe_menu_update', 'menu_dl_main', pokes=upd(**kw), note=note)
for sel in (0, 1):
    pk = upd(sel=sel, dt=0.0, hl=[1.0] * 10) + [(0x803B6610 + 0x3C * i + 8, 4, EQ) for i in range(4)]
    pk += [(0x803B6610 + 0x3C8, 4, F32(6.2831854820251465))]          # bar angle == the wrap constant, dt 0
    pk += [(0x803B6A58, 4, F32(12.5)), (0x803B6610 + 0x3F8, 4, F32(-7.0)), (0x803B6610 + 0x434, 4, F32(-7.0)),
           (0x803B6610 + 0x430, 4, F32(-7.0)), (0x803B6610 + 0x30, 4, F32(-3.0)), (0x803B6610 + 0x3C + 0x30, 4, F32(-3.0))]
    case('fe_menu_update', 'menu_dl_main', pokes=pk, note='highlights == threshold, bar == wrap, dt 0, x0 12.5, stale copies (sel %d)' % sel)
case('fe_menu_update', 'menu_dl_main', pokes=upd() + [(0x803B6A48, 4, 0x01000000)], note='setup word high byte only')
case('fe_menu_update', 'menu_dl_main', pokes=upd() + [(0x803B6A48, 4, 0x00000100)], note='setup word second byte only')
# call-log cases: every leaf callee stubbed with its arguments logged (the
# compare then covers the call sequence and arguments). memcpy (0x80007C68) runs: its only calls fill the locals of the bar's and the marker's
# previous position, which a stub would leave as whatever the ROM's frame cells hold
UL = ['8008AE8C/3', '8008B0D8/3', '8008B32C/3', '800B5898/2fx', '800B24EC:7777/5', '8008D870/3', '800B5940/2fx', '800FD754/5']
for note, kw in [('defaults', {}), ('sel 3 rows all, x0', dict(sel=3, rows=(1,) * 10, held=0x100, a1=1, hl=[0.2, 2.0, 1.6, 0.5, 3.0, 0, 0, 1, 2, 3])),
                 ('row 0 off, snap', dict(sel=1, snap=1, rows=(0, 1, 0, 1, 1, 1, 0, 0, 0, 0))),
                 ('equal highlights, dt 0', dict(sel=2, dt=0.0, hl=[1.5707963705062866] * 10))]:
    case('fe_menu_update', 'menu_dl_main', pokes=upd(**kw) + [(0x803B6A58, 4, F32(12.5))], stubs=UL, note='call log: ' + note)
EL = ['800C92DC/0fg', '800C9194/2', '800B8374', '80007C68/3', '80092E2C:5555/4', '8008E398:1234/4', '8008E06C/2', '800B24EC:7777/5',
      '8008D870/3', '800B5898/2fx', '8008B32C/3', '800B5940/2fx', '800B82C8', '800B37E8:4567/4', '800B6138']
for spd, a1, hpat in [(5, 0, 'all'), (0x20, 1, 'odd'), (2, 0, 'even')]:
    pk = [(0x80146116, 1, spd), (0x80146114, 1, 0x1B), (0x801164A1, 1, a1), (0x803B6A74, 4, 0x11223344), (0x80140BDC, 1, 3),
          (0x801141BC, 4, 0xA5A5A5A5), (0x803B6610 + 0x2C4, 4, 0x77), (0x803B6A70, 4, 9), (0x803B427C, 4, 0x41000000), (0x803B4280, 4, 5)]
    for i in range(18):
        neg = hpat == 'all' or (hpat == 'odd' and i % 2) or (hpat == 'even' and not i % 2)
        pk += [(0x803B6610 + 0x3C * i + 4, 4, 0xFFFFFFFF if neg else 0x20 + i), (0x803B6610 + 0x3C * i, 4, i % 4)]
    case('fe_menu_enter', 'c1', pokes=pk, stubs=EL, note='call log: speed byte %X 64A1 %d handles %s' % (spd, a1, hpat))
    case('fe_menu_enter', 'menu_dl_main', pokes=pk, stubs=ES2, note='stale words: speed byte %X 64A1 %d handles %s' % (spd, a1, hpat))

# ---- main menu screen callback 0x803AE1C0 / 3D text 0x803ADDA8 / title_pos_calc 0x800A6244 ----
# the text / display-list callees fault in mipsi without a live RDP list: stubbed on both sides
# with their arguments logged (call sequence + arguments compared); title_pos_calc, the row test
# 0x8038F744 and sprintf run as ROM code.
DS = ['800B65B4/0fx', '800B669C/2', '800B42F0/1', '800B74A0/1', '800B71A0:64/2', '800B71D4/3', '800ED66C/0fx', '800B7360/4',
      '800BEA3C/2', '800B3F50:2']
W = [F32(v) for v in (2.7925267219543457, 0.3490658402442932, 2.4434609413146973, 0.6981316804885864, 1.5707963705062866)]
def mpk(sel=0, rows=(1, 1, 1, 1, 1, 0, 0, 0, 0, 0), hl=None, hlw=None, npl=4, cnt=1, setup=1, held=0, a1=0):
    pk = [(0x803B6A48, 4, setup), (0x803B6A68, 4, sel), (0x803B6A6C, 4, npl), (0x8014A108, 2, cnt), (0x80156944, 4, held), (0x801164A1, 1, a1)]
    pk += [(0x803B65E4 + i, 1, rows[i]) for i in range(10)]
    if hl is not None:
        pk += [(0x803B6610 + 0x3C * i + 8, 4, F32(hl[i])) for i in range(10)]
    if hlw is not None:
        pk += [(0x803B6610 + 0x3C * i + 8, 4, hlw[i]) for i in range(10)]
    return pk
ALLR = (1,) * 10
MD = [
    ('real', {}),
    ('windows', dict(rows=ALLR, held=0x100, a1=1, hl=[0.0, 0.5, 1.0, 2.6, 3.14, 0.2, 2.5, 2.9, 1.6, 0.7])),
    ('window edges', dict(rows=ALLR, held=0x100, a1=1, hlw=[W[0], W[1], W[2], W[3], W[4], W[0], W[1], W[2], W[3], W[4]])),
    ('sel 2, 1 pad, count 1', dict(sel=2, npl=1, cnt=1)),
    ('sel 0, 2 pads, count 2', dict(sel=0, npl=2, cnt=2, hl=[3.14, 0, 0, 0, 0, 0, 0, 0, 0, 0])),
    ('sel 0, 3 pads, count 4', dict(sel=0, npl=3, cnt=4, hl=[0.1, 0, 0, 0, 0, 0, 0, 0, 0, 0])),
    ('sel 4, 4 pads, count 3', dict(sel=4, npl=4, cnt=3)),
    ('row 0 disabled', dict(rows=(0, 1, 1, 1, 1, 0, 0, 0, 0, 0), sel=1)),
    ('row 0 hidden', dict(hl=[1.0, 0, 0, 0, 0, 0, 0, 0, 0, 0])),
    ('no pads', dict(npl=0, cnt=1, sel=0)),
]
for note, kw in MD:
    case('fe_menu_draw3d', 'menu_dl_main', pokes=mpk(**kw), stubs=DS, note=note)
for dm in ['fr_900', 'c1']:
    case('fe_menu_draw3d', dm, stubs=DS, note='real state')
# sprintf logged too (its buffer is a stack local: only the call shows the format / value);
# a row-table byte past row 9 set (the loop bound); a selected-row word with only its high byte set
DSP = DS + ['800B4360/3']
for kw in [dict(sel=0, npl=3, cnt=2), dict(sel=0x01000000, npl=2, cnt=1)]:
    case('fe_menu_draw3d', 'menu_dl_main', pokes=mpk(**kw) + [(0x803B65EE, 1, 1)], stubs=DSP, note='sprintf logged, row byte 10 set, sel %X' % kw['sel'])
    case('fe_menu_screen', 'menu_dl_main', [0x80146290], pokes=mpk(setup=0, **kw) + [(0x803B65EE, 1, 1)], stubs=DSP,
         note='flat, sprintf logged, row byte 10 set, sel %X' % kw['sel'])
FL = [
    ('real (3D)', {}), ('flat, real rows', dict(setup=0)), ('flat, setup word 2', dict(setup=2)),
    ('flat, all rows, sel 3', dict(setup=0, sel=3, rows=ALLR, held=0x100, a1=1)),
    ('flat, sel 0, count 2', dict(setup=0, sel=0, cnt=2)), ('flat, sel 1, count 1', dict(setup=0, sel=1, cnt=1)),
    ('flat, sel 2, count 4', dict(setup=0, sel=2, cnt=4)), ('flat, sel 0, count 3', dict(setup=0, sel=0, cnt=3)),
    ('flat, row 0 disabled', dict(setup=0, sel=1, rows=(0, 1, 1, 0, 1, 0, 0, 0, 0, 0))),
    ('flat, sel 9 disabled', dict(setup=0, sel=9, cnt=5)),
]
for note, kw in FL:
    case('fe_menu_screen', 'menu_dl_main', [0x80146290], pokes=mpk(**kw), stubs=DS, note=note)
for dm in ['fr_900', 'c1', 'a1']:
    case('fe_menu_screen', dm, [0x80146290], stubs=DS, note='real state')
# title_pos_calc: real nodes, and a designed gfx state (0x807F0E00: 3x3 matrix, position +0x24)
# / node (0x807F0D40) / screen record (index 1, 0x8017A558) / outputs (0x807F0D00 xy, 0x807F0D10 cam)
for dm in ['menu_dl_main', 'fr_900', 'c1']:
    for node in (0x803B68D4, 0x803B6898, 0x803B6640, 0x803B6A00):
        for cam in (0, 0x807F0D10):
            case('title_pos', dm, [0, node, 0x80150B70, cam, 0x807F0D00], note='real node %X cam %X' % (node, cam))
GF, ND, R1 = 0x807F0E00, 0x807F0D40, 0x8017A558
def tp(m, pos, node, rec=(0.5, 0.75, 320.0, 240.0, 160.0, 120.0), lim=None):
    pk = [(GF + 4 * i, 4, F32(v)) for i, v in enumerate(m)] + [(GF + 0x24 + 4 * i, 4, F32(v)) for i, v in enumerate(pos)]
    pk += [(ND + 4 * i, 4, F32(v)) for i, v in enumerate(node)] + [(R1 + 0x1C + 4 * i, 4, F32(v)) for i, v in enumerate(rec)]
    if lim:
        pk += [(0x80123BD4, 4, F32(lim[0])), (0x80123BD8, 4, F32(lim[1]))]
    return pk
I3 = (1, 0, 0, 0, 1, 0, 0, 0, 1)
RT = (0.8, 0.6, 0, -0.6, 0.8, 0, 0, 0, 1.5)
for note, kw in [
        ('in view', dict(m=RT, pos=(1, 2, 3), node=(11, -7, 40))), ('behind (depth clamp)', dict(m=I3, pos=(0, 0, 10), node=(3, 4, 2))),
        ('depth exactly 2.5', dict(m=I3, pos=(0, 0, 0), node=(1, 1, 2.5))), ('far left (x < -32768)', dict(m=I3, pos=(0, 0, 0), node=(-1e6, 0, 3))),
        ('far right (x > limit)', dict(m=I3, pos=(0, 0, 0), node=(1e6, 0, 3))), ('far up (y < -32768)', dict(m=I3, pos=(0, 0, 0), node=(0, 1e6, 3))),
        ('far down (y > limit)', dict(m=I3, pos=(0, 0, 0), node=(0, -1e6, 3))), ('x exactly -32768', dict(m=I3, pos=(0, 0, 0), node=(-65856, 0, 1), rec=(1, 1, 1, 240, 0, 120))),
        ('x exactly at the limit', dict(m=I3, pos=(0, 0, 0), node=(1000, 0, 4), rec=(1, 1, 1, 240, 0, 120), lim=(250.0, 32767.0))),
        ('y exactly at the limit', dict(m=I3, pos=(0, 0, 0), node=(0, -1000, 4), rec=(1, 1, 1, 1, 160, 0), lim=(32767.0, 250.0))),
        ('y exactly -32768', dict(m=I3, pos=(0, 0, 0), node=(0, 131072, 4), rec=(1, 1, 1, 1, 160, 0))),
        ('lower limits', dict(m=RT, pos=(5, 5, 5), node=(30, 20, 9), lim=(100.0, 100.0)))]:
    for cam in (0, 0x807F0D10):
        case('title_pos', 'c1', [1, ND, GF, cam, 0x807F0D00], pokes=tp(**kw), note=note + ' cam %X' % cam)
# 0x8008E398 -> 0x8008E26C (a0, a1, (s16)a2, a3): string objects as the menu enter creates them
for dm in ['c1', 'menu_dl_main']:
    for a2 in (0xFFFFFFFF, 0x00012345, 0x7):
        for a3 in (0, 0x42000):
            case('obj_create16', dm, [0x803B8CE0, 0x8011418C, a2, a3], note='a2 %X flags %X' % (a2, a3))

# ---- players screen handler 0x8039842C (boot_players.c) -------------------------------
# every callee stubbed with its arguments logged; the overlay statics also log their implicit
# interface (a s0, b s1, c s3, k the caller's word sp+0). 0x80394564 reads only a1 (x: a0 is dead).
def plst(a361c=0, ccefc=1):
    return ['80397FFC', '80396FA0/0a', '80394B00/0ab', '80394564/2x', '803968C0/0c', '80395E8C/0a', '80394DD8/0k',
            '800D91A0', '80394834', '803949CC', '800B5570/1', '800C84C0/2', '800FD7E8/2', '800F2A28',
            '800A361C:%X/1' % a361c, '800B5FC4/1', '800B55FC/1', '800A3424/2', '800C7308/1', '800CCEFC:%X/1' % ccefc, '800B4DA4/1']
PL = ['fr_1200', 'menu_dl_p1', 'fx:players']
OBJ = [0x807F1000 + 0x80 * i for i in range(4)]      # fake car objects: obj -> node (+0x10) -> +8 -> rec (+0x10, byte id +0x10)
# The records of a profile node do not overlap, as in the game (handles 0x8013C128, slots 0x8013E5D8, note handles 0x80144C60, notes 0x80144DC0): the
# node o (ProfileRef, 4 bytes), its slot at o + 0x10 (ProfileSlot, 48 bytes), and the note handle (PakNoteHandle) and its note record (PakNote,
# 76 bytes) at NOTE(o) = o + 0x6000, the record 0x10 after the handle; the pad (port) is byte +0x10 of the record (PORT(o)).
def NOTE(o): return o + 0x6000
def PORT(o): return NOTE(o) + 0x20
def note_chain(o, rid):
    return [(NOTE(o), 4, NOTE(o) + 0x10), (PORT(o), 1, rid)]
def objs(i, rid=3, has8=1):
    o = OBJ[i]
    return [(o, 4, o + 0x10), (o + 0x10 + 8, 4, NOTE(o) if has8 else 0)] + note_chain(o, rid)
def plpk(n=1, sub=(0, 0, 0, 0), e=1, state=0x20, setup=1, flags=(0, 0, 0, 0), cars=None, lock=(0, 0, 0, 0), req=0, link=0, lst=0, has8=1):
    pk = [(0x801174BC, 4, e), (0x801174B4, 4, state), (0x8014A108, 2, n), (0x803B5ED0, 1, setup), (0x803B5ED4, 4, req),
          (0x80157244, 1, link), (0x8012E6E0, 4, lst)]
    for i in range(4):
        pk += [(0x803BACE0 + 4 * i, 4, sub[i]), (0x8014A118 + 0x4C * i + 4, 4, flags[i]), (0x8015418C + i, 1, lock[i])]
        if cars is not None:
            pk += [(0x8014A118 + 0x4C * i + 0x48, 4, cars[i])] + (objs(i, has8=has8) if cars[i] == OBJ[i] else [])
    return pk
for dm in PL:
    case('fe_players', dm, stubs=plst(), note='real state')
    case('fe_players', dm, pokes=[(0x803B5ED0, 1, 0)], stubs=plst(), note='real state, not set up')
# every sub-state (0..6, 7 = default, 0x80000000 unsigned) x 1..4 players
for sub in [(0, 1, 2, 3), (4, 5, 6, 7), (1, 1, 1, 1), (3, 0, 0x80000000, 4), (2, 2, 5, 6)]:
    for n in (1, 2, 4):
        case('fe_players', 'fr_1200', pokes=plpk(n=n, sub=sub, cars=OBJ, flags=(1, 4, 7, 0)), stubs=plst(), note='sub %s n %d' % (sub, n))
# sub-state 1: car object NULL / no +8 node / 0x800A361C true or false / input bit 2
for cars, has8, a3, fl in [((0, 0, 0, 0), 1, 0, 0), (OBJ, 0, 0, 0), (OBJ, 0, 0, 4), (OBJ, 1, 1, 0), (OBJ, 1, 0, 0), (OBJ, 1, 0, 4), (OBJ, 1, 0, 3)]:
    # (all players in sub-state 1 -> confirm 1 at once: 0x800CCEFC answers 0 for a NULL car, as the ROM would fault on it)
    case('fe_players', 'menu_dl_p1', pokes=plpk(n=2, sub=(1, 1, 0, 0), cars=cars, has8=has8, flags=(fl, fl, 0, 0)), stubs=plst(a361c=a3, ccefc=1 if cars[0] else 0),
         note='sub 1 car %s +8 %d 361C %d flags %X' % ('set' if cars[0] else 'NULL', has8, a3, fl))
# sub-state 2: locked / not; 5 / 6 input & 7 none / some
for lk in [(0, 1, 0, 0), (1, 0, 1, 0)]:
    case('fe_players', 'fr_1200', pokes=plpk(n=3, sub=(2, 2, 2, 0), cars=OBJ, lock=lk), stubs=plst(), note='sub 2 lock %s' % (lk,))
for fl in [(0, 8, 0x10, 0), (1, 2, 4, 0)]:
    case('fe_players', 'fr_1200', pokes=plpk(n=3, sub=(5, 6, 5, 0), cars=OBJ, flags=fl), stubs=plst(), note='sub 5/6 flags %s' % (fl,))
# entry check (flag 0x801174BC != 1): entered from itself; cars default slots / listed / unknown; n 0..4
SLOT = [0x80146150 + 4 * i for i in range(4)]
LST = 0x807F1400      # car-object list: node -> (+0) link record -> (+0) next node
def lst(nodes):
    # a fake car object o (OBJ) is its own list node: o -> R = o + 0x10 (R + 0 = the next node, R + 8 -> the
    # id chain); any other node gets a bare link record at LST
    pk = [(0x8012E6E0, 4, nodes[0] if nodes else 0)]
    for k, nd in enumerate(nodes):
        nxt = nodes[k + 1] if k + 1 < len(nodes) else 0
        if nd in OBJ:
            pk += [(nd, 4, nd + 0x10), (nd + 0x10, 4, nxt)]
        else:
            lk = LST + 0x40 * k      # a bare slot record (48 bytes): the next node at +0
            pk += [(nd, 4, lk), (lk, 4, nxt)]
    return pk
for n in (0, 1, 2, 4):
    case('fe_players', 'fr_1200', pokes=plpk(n=n, e=0x20, state=0x20, cars=SLOT), stubs=plst(), note='entry: from itself n %d' % n)
    case('fe_players', 'fr_1200', pokes=plpk(n=n, e=0, state=0x20, cars=SLOT), stubs=plst(), note='entry: from state 0 n %d' % n)
    case('fe_players', 'fr_1200', pokes=plpk(n=n, e=0x10, state=0x20, cars=SLOT), stubs=plst(), note='entry: default slots n %d' % n)
for note, cars, nodes in [('listed', [OBJ[0], OBJ[1], SLOT[2], SLOT[3]], [OBJ[2], OBJ[1], OBJ[0]]),
                          ('one not listed', [OBJ[0], OBJ[1], SLOT[2], SLOT[3]], [OBJ[0]]),
                          ('empty list', [OBJ[0], SLOT[1], SLOT[2], SLOT[3]], []),
                          ('second slot swapped', [SLOT[0], SLOT[0], SLOT[2], SLOT[3]], [OBJ[3]])]:
    for n in (2, 4):
        pk = [p for p in plpk(n=n, e=0x10, state=0x20) if p[0] != 0x8012E6E0]
        pk += [(0x8014A118 + 0x4C * i + 0x48, 4, cars[i]) for i in range(4)] + lst(nodes)
        case('fe_players', 'menu_dl_p1', pokes=pk, stubs=plst(), note='entry: %s n %d' % (note, n))
# (unreachable outcomes: 0x803989F4 blez a1 under s1 < a1, 0x80398AAC confirm 2 with n <= 0, which the
# all-in-sub-state-1 test turns into confirm 1)
# confirm requests: 1 (all activate / one fails at 0x800CCEFC; objects not owned released), 2 (back), 3 (other)
for req, cc, nodes, n in [(1, 1, [OBJ[0], 0x807F1300, OBJ[1]], 2), (1, 0, [OBJ[0]], 3), (1, 1, [], 4), (1, 1, [0x807F1300], 0),
                          (2, 1, [], 3), (2, 1, [], 0), (3, 1, [], 2), (0, 1, [], 2)]:
    pk = [p for p in plpk(n=n, sub=(5, 5, 5, 5), req=req, cars=OBJ) if p[0] != 0x8012E6E0] + lst(nodes)
    case('fe_players', 'fr_1200', pokes=pk, stubs=plst(ccefc=cc), note='confirm %d CCEFC %d nodes %d n %d' % (req, cc, len(nodes), n))
# all players in sub-state 1 sets the request (n 0 too); link flag leaves to state 4
case('fe_players', 'fr_1200', pokes=plpk(n=2, sub=(1, 1, 0, 0), cars=OBJ, flags=(0, 0, 0, 0)) + [(0x80157244, 1, 1)], stubs=plst(), note='link flag')
case('fe_players', 'menu_dl_p1', pokes=plpk(n=0, req=0), stubs=plst(), note='no players: request 1')
case('fe_players', 'menu_dl_p1', pokes=plpk(n=1, sub=(0x01000001, 0, 0, 0), req=0), stubs=plst(), note='sub-state word high byte')

# ---- players screen set-up 0x80397FFC -------------------------------------------------
# (unreachable: the IDO division traps 0x80398144 / 0x80398154 / 0x8039815C, break 7 / break 6)
def psst(lh=0xE):
    return ['800A3424/2', '80394834', '80394B00/0ab', '800B42F0/1', '800B3F50:%X' % lh, '80397AD8/0k', '80394564/2x',
            '800A6404/1', '800B8374', '800B3B4C:807F2000/6', '800B37E8:55/4', '800B6138']
for dm in PL:
    case('fe_pl_setup', dm, stubs=psst(), note='real state')
for n in (0, 1, 2, 3, 4):
    for lh in (0xE, 7, 1):
        cars = [OBJ[0], 0, OBJ[2], OBJ[3]]
        case('fe_pl_setup', 'fr_1200', pokes=plpk(n=n, cars=cars) + [(0x803B5CFC + n * 0x60, 4, 0xB4 + 3 * n)], stubs=psst(lh),
             note='n %d line height %d' % (n, lh))
case('fe_pl_setup', 'menu_dl_p1', pokes=plpk(n=2, cars=OBJ) + [(0x803B5CFC + 0xC0, 4, 0xFFFFFF00)], stubs=psst(9), note='negative height')

# ---- per-pad status 0x80394834 ----------------------------------------------------------
def pads(present=(1, 1, 1, 1), st=(0, 0, 0, 0)):
    return [(0x80156CF0 + 0x10 * k, 1, present[k]) for k in range(4)] + [(0x803BAC20 + 4 * k, 4, st[k] & 0xFFFFFFFF) for k in range(4)]
def pdst(a=1, b=0, c=0, d=5, e=0x10, f=0):
    return ['800A1A3C:%X/1' % a, '800A35F8:%X/1' % b, '80094FC4:%X/1' % c, '800A35BC:%X/1' % d, '800A3508:%X/1' % e, '800A3518:%X/1' % f]
for dm in PL:
    case('fe_pl_pads', dm, stubs=pdst(), note='real state')
for note, kw, sk in [('no pads', dict(present=(0, 0, 0, 0)), {}), ('1A3C 0', dict(), dict(a=0)), ('35F8 set', dict(), dict(b=1)),
                     ('4FC4 set', dict(), dict(c=1)), ('not busy, 3518 0', dict(), dict(d=0x20, e=0x10, f=0)),
                     ('not busy, 3518 set', dict(), dict(d=0x20, e=0x10, f=1)), ('equal (not below)', dict(), dict(d=0x10, e=0x10, f=1)),
                     ('busy (below, unsigned)', dict(), dict(d=0xFFFFFFFF, e=0x10)), ('error statuses', dict(st=(-1, -4, 2, -3), present=(1, 0, 1, 1)), {})]:
    nodes = [OBJ[0], OBJ[1], OBJ[2]]
    pk = pads(**kw) + lst(nodes) + objs(0, rid=0) + objs(1, rid=2) + objs(2, rid=0)
    pk += [(0x8014A108, 2, 3), (0x803BADBC, 1, 0), (0x803BADBD, 1, 2), (0x803BADBE, 1, 0)] + [(0x803BA888 + 4 * i, 4, 0) for i in range(4)]
    case('fe_pl_pads', 'fr_1200', pokes=pk, stubs=pdst(**sk), note=note)
# ---- row flags 0x80394564 (a1 = player, -1 every player) ---------------------------------
def rows(sub=(0, 0, 0, 0), q=(0, 1, 2, 3), st=(0, 1, 3, 8), busy=(0, 1, 0, 1), n=4):
    pk = [(0x8014A108, 2, n)] + [(0x803BACE0 + 4 * i, 4, sub[i]) for i in range(4)] + [(0x803BADBC + i, 1, q[i] & 0xFF) for i in range(4)]
    return pk + [(0x803BAC20 + 4 * k, 4, st[k] & 0xFFFFFFFF) for k in range(4)] + [(0x803BAC68 + 4 * k, 4, busy[k]) for k in range(4)]
for dm in PL:
    for a1 in (0xFFFFFFFF, 0, 1):
        case('fe_pl_rows', dm, [0x12345678, a1], note='real state a1 %X' % a1)
for note, kw in [('mixed', {}), ('sub 4', dict(sub=(4, 4, 0, 4))), ('negative status', dict(st=(-1, -4, 0x1FF, 0x80), busy=(1, 0, 1, 0))),
                 ('status 8+', dict(st=(9, 0x100, 7, 2))), ('shared pad', dict(q=(1, 1, 3, 3), sub=(4, 0, 1, 4))), ('n 0', dict(n=0)), ('n 2', dict(n=2))]:
    for a1 in (0xFFFFFFFF, 2, 3):
        case('fe_pl_rows', 'fr_1200', [0, a1], pokes=rows(**kw), note='%s a1 %X' % (note, a1))
case('fe_pl_rows', 'fr_1200', [0, 5], pokes=rows(n=1), note='a1 past the count (still one entry)')
# ---- enter sub-state 0x80394B00 (s0 = player, s1 = sub-state) ----------------------------
ENST = ['80394564/2x', '80002790/3']
for dm in PL:
    for k in (0, 1, 3, 4, 5):
        case('fe_pl_enter', dm, [0, k], stubs=ENST, note='real state k %d' % k)
for p in (0, 1, 3):
    for note, cars, nodes, sub, row, has8 in [
            ('not listed', OBJ, [], 0, 5, 1), ('no list, sub 3', OBJ, [], 3, 4, 1), ('listed first', OBJ, [OBJ[p], OBJ[(p + 1) % 4]], 0, 5, 1),
            ('listed after 2 same id', OBJ, [OBJ[(p + 1) % 4], OBJ[(p + 2) % 4], OBJ[p]], 1, 3, 1), ('listed, row 2', OBJ, [OBJ[p]], 0, 2, 1),
            ('listed, row 11', OBJ, [OBJ[p]], 0, 11, 1), ('listed, empty +8 node', OBJ, [OBJ[p]], 4, 6, 0), ('listed, row 9 (cap 10)', OBJ, [OBJ[(p + 1) % 4], OBJ[(p + 2) % 4], OBJ[(p + 3) % 4], OBJ[p]], 0, 9, 1)]:
        pk = [x for x in plpk(n=4, sub=(sub,) * 4, cars=cars, has8=has8) if x[0] != 0x8012E6E0] + lst(nodes)
        pk += [(0x803BAD80 + 4 * i, 4, row) for i in range(4)] + [(0x8014A118 + 0x4C * i + 1, 1, 0x40 + i) for i in range(4)]
        pk += [(PORT(OBJ[i]), 1, 5) for i in range(4)]       # every object id 5: the same-id count
        case('fe_pl_enter', 'fr_1200', [p, 0], pokes=pk, stubs=ENST, note='p %d k 0 %s' % (p, note))
    for k in (3, 4, 2, 6):
        case('fe_pl_enter', 'menu_dl_p1', [p, k], pokes=plpk(n=4, cars=OBJ), stubs=ENST, note='p %d k %d' % (p, k))

# enter, remaining outcomes: car not in a nonempty list; not listed with row 11; ids that differ; the
# cap at 10 (nine earlier objects with the same id); pads: the error marks with no players.
# (dead: 0x80394BE0 the sign test of byte << 2, 0x80394C68 an empty list on the listed path,
#  0x80394CBC the walk ending without reaching the listed object; rows 0x80394790 B[1] is never 0)
X9 = [0x807F3000 + 0x80 * i for i in range(10)]
def xobj(o, rid, nxt):
    return [(o, 4, o + 0x10), (o + 0x10, 4, nxt), (o + 0x18, 4, NOTE(o))] + note_chain(o, rid)
for p in (0, 2):
    base = [x for x in plpk(n=4, sub=(0,) * 4, cars=OBJ) if x[0] != 0x8012E6E0]
    case('fe_pl_enter', 'fr_1200', [p, 0], pokes=base + lst([OBJ[(p + 1) % 4], OBJ[(p + 2) % 4]]), stubs=ENST, note='p %d car not in the list' % p)
    case('fe_pl_enter', 'fr_1200', [p, 0], pokes=base + lst([]) + [(0x803BAD80 + 4 * p, 4, 11)], stubs=ENST, note='p %d not listed row 11' % p)
    pk = base + lst([OBJ[(p + 1) % 4], OBJ[(p + 2) % 4], OBJ[p]]) + [(0x803BAD80 + 4 * p, 4, 5), (PORT(OBJ[(p + 1) % 4]), 1, 7), (PORT(OBJ[p]), 1, 9), (PORT(OBJ[(p + 2) % 4]), 1, 9)]
    case('fe_pl_enter', 'fr_1200', [p, 0], pokes=pk, stubs=ENST, note='p %d ids differ' % p)
    pk = base + [(0x8012E6E0, 4, X9[0])] + [(0x803BAD80 + 4 * p, 4, 4), (PORT(OBJ[p]), 1, 5), (OBJ[p], 4, OBJ[p] + 0x10), (OBJ[p] + 0x10, 4, 0)]
    for i in range(9):
        pk += xobj(X9[i], 5, X9[i + 1] if i < 8 else OBJ[p])
    case('fe_pl_enter', 'fr_1200', [p, 0], pokes=pk, stubs=ENST, note='p %d nine earlier same-id objects (cap 10)' % p)
case('fe_pl_pads', 'fr_1200', pokes=pads(st=(-1, -2, -3, -4)) + [(0x8014A108, 2, 0)], stubs=pdst(), note='error statuses, no players')

# ---- player entry 0x80397AD8 (p = low byte of the caller's sp+0) ------------------------
# the text / object callees fault in mipsi (no live object pool on every dump): stubbed and logged
ENTS = ['80007C68/3', '80092E2C:807F2100/4', '8008E398:12345/4', '8008E06C/2', '8008AE8C/3', '8008B0D8/3', '800B24EC:807F2200/6',
        '8008D870/3', '800B5898/2fx', '8008B32C/3', '800B5940/2fx', '800B82C8']
for dm in PL:
    for pw in (0, 1, 3, 0xFFFFFF02):
        case('fe_pl_entry', dm, [pw], stubs=ENTS, note='real state p word %X' % pw)
for n in (1, 2, 4):
    for p in (0, 2):
        B = 0x803B470C + 0x580 * p
        pk = [(0x8014A108, 2, n), (0x80140BDC, 1, 1 + p)]
        pk += [(B + 0x40 * j + 4, 4, 0xFFFFFFFF if j % 3 != 1 else 0x30 + j) for j in range(22)] + [(B + 0x40 * j, 4, j % 11) for j in range(22)]
        case('fe_pl_entry', 'fr_1200', [p], pokes=pk, stubs=ENTS, note='n %d p %d, handles mixed, ids 0..10' % (n, p))

# ---- sub-state 0 cursor 0x80396FA0 (s0 = player) and its three tests ------------------------
# a car-object list as the game links it: node -> R (R + 0 next node, R + 4 previous node, R + 8 -> id
# chain); head 0x8012E6E0, tail 0x8012E6E4. Objects at CL (0x80 apart), ids from the tuple.
CL = 0x807F4000
def clist(ids):
    nodes = [CL + 0x80 * i for i in range(len(ids))]
    pk = [(0x8012E6E0, 4, nodes[0] if nodes else 0), (0x8012E6E4, 4, nodes[-1] if nodes else 0)]
    for i, nd in enumerate(nodes):
        R = nd + 0x10
        pk += [(nd, 4, R), (R, 4, nodes[i + 1] if i + 1 < len(nodes) else 0), (R + 4, 4, nodes[i - 1] if i > 0 else 0),
               (R + 8, 4, NOTE(nd))] + note_chain(nd, ids[i])
    return pk, nodes
def chpk(p=0, n=2, row=0, sel=0, a=(1,) * 14, pad=0, chg=0, inp=0, ev=0, subs=(0, 0, 0, 0), cars=(0, 0, 0, 0), ids=(0, 1, 0, 2, 0)):
    pk, nodes = clist(ids)
    pk += [(0x8014A108, 2, n), (0x803BAD80 + 4 * p, 4, row & 0xFFFFFFFF), (0x803BAC80 + 4 * p, 4, nodes[sel - 1] if sel else 0),
           (0x803BADBC + p, 1, pad & 0xFF), (0x803BADB8 + p, 1, chg), (0x8014A118 + 0x4C * p + 4, 4, inp), (0x8014A118 + 0x4C * p + 0xC, 4, ev)]
    pk += [(0x803BAD00 + 14 * p + j, 1, a[j]) for j in range(14)] + [(0x803BACE0 + 4 * q, 4, subs[q]) for q in range(4)]
    pk += [(0x8014A118 + 0x4C * q + 0x48, 4, (nodes[cars[q] - 1] if cars[q] > 0 else 0)) for q in range(4)]
    return pk
def chst(cc=1):
    return ['800B5FC4/1', '80394564/2x', '80394B00/0ab', '800CCEFC:%X/1' % cc, '800A3424/2', '800B5F88/1', '800B5F4C/1']
for dm in PL:
    case('fe_pl_choose', dm, [0], stubs=chst(), note='real state')
ALLA = (1,) * 14
CARS_OFF = (1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1)
CASES = [
    ('row 0, A', dict(row=0, inp=1)), ('row 5 car, A', dict(row=5, sel=3, inp=1)), ('row 0, B', dict(row=0, inp=2)),
    ('row 0, B changed', dict(row=0, inp=2, chg=1)), ('row 4 car, B', dict(row=4, sel=1, inp=2)),
    ('row 4 car, B changed', dict(row=4, sel=1, inp=2, chg=1)), ('row 4 car, B changed, CCEFC 0', dict(row=4, sel=1, inp=2, chg=1), 0),
    ('row 11, B', dict(row=11, inp=2)), ('row 12, B', dict(row=12, inp=2)), ('row 13, B', dict(row=13, inp=2)),
    ('row 2, B', dict(row=2, inp=2)), ('start', dict(row=0, inp=4)), ('A+B+start', dict(row=0, inp=7)),
    ('right row 0', dict(row=0, ev=0x2000)), ('right row 0 changed', dict(row=0, ev=0x2000, chg=1)), ('left row 6', dict(row=6, sel=5, ev=0x1000)),
    ('right row 1', dict(row=1, ev=0x2000, pad=3)), ('right row 1 pad 1', dict(row=1, ev=0x2000, pad=1)), ('left row 1 pad 0', dict(row=1, ev=0x1000, pad=0)),
    ('left row 1 pad 2', dict(row=1, ev=0x1000, pad=2)), ('right+left row 1', dict(row=1, ev=0x3000, pad=2)), ('right row 2', dict(row=2, ev=0x2000)),
    ('right row 12', dict(row=12, ev=0x2000)),
    ('up row 0', dict(row=0, ev=0x400)), ('up row 1', dict(row=1, ev=0x400)), ('up row 3 sel 3 pad 0', dict(row=3, sel=3, pad=0, ev=0x400)),
    ('up row 3 sel 1', dict(row=3, sel=1, pad=0, ev=0x400)), ('up row 5 sel 5', dict(row=5, sel=5, ev=0x400)), ('up row 5 no sel', dict(row=5, ev=0x400)),
    ('up row 12', dict(row=12, ev=0x400)), ('up, cars off', dict(row=12, ev=0x400, a=CARS_OFF)), ('up row 3, A[3] 0', dict(row=3, sel=1, ev=0x400, a=CARS_OFF)),
    ('down row 0', dict(row=0, ev=0x800)), ('down row 2', dict(row=2, ev=0x800, pad=0)), ('down row 2 pad 2', dict(row=2, ev=0x800, pad=2)),
    ('down row 10 sel 1', dict(row=10, sel=1, ev=0x800)), ('down row 10 sel 5', dict(row=10, sel=5, ev=0x800)), ('down row 13', dict(row=13, ev=0x800)),
    ('down, cars off', dict(row=2, ev=0x800, a=CARS_OFF)), ('down, pad 9 (no car)', dict(row=2, ev=0x800, pad=9)), ('up, pad -1', dict(row=11, ev=0x400, pad=-1)),
    ('down row 10, A[10] 0', dict(row=10, sel=1, ev=0x800, a=CARS_OFF)),
    ('row disabled', dict(row=7, sel=3, a=CARS_OFF)), ('row 0 disabled', dict(row=0, a=(0,) + (1,) * 13)),
    ('car taken by player 1', dict(row=4, sel=3, cars=(0, 3, 0, 0))), ('row 11, other in 3', dict(row=11, subs=(0, 3, 0, 0))),
    ('row 12, other in 4', dict(row=12, subs=(0, 4, 0, 0))), ('row 11, self in 3', dict(row=11, subs=(3, 0, 0, 0))),
    ('row 13 wrap up', dict(row=0, a=(0,) * 13 + (1,))), ('down from 13 wraps', dict(row=13, ev=0x800, a=(1, 0) + (1,) * 12)),
    ('up into 12 taken', dict(row=13, ev=0x400, subs=(0, 4, 3, 0), n=3)), ('down into 11 taken', dict(row=10, ev=0x800, subs=(0, 3, 0, 0), a=CARS_OFF)),
    ('row -1 word', dict(row=-1)), ('row 14 word', dict(row=14, ev=0x800)), ('down skips taken car', dict(row=3, sel=1, ev=0x800, cars=(0, 3, 0, 0))),
    ('up skips taken car', dict(row=8, sel=5, ev=0x400, cars=(0, 3, 0, 0))), ('sub-state 0, A on row 1', dict(row=1, inp=1)),
    ('empty list, down', dict(row=2, ev=0x800, ids=())), ('empty list, up', dict(row=11, ev=0x400, ids=())),
    # the entry search (current row disabled / not acceptable) through every kind of row
    ('search lands on row 2', dict(row=3, a=(1, 1, 1, 0) + (1,) * 10)), ('search walks back a car', dict(row=6, sel=3, pad=0, a=(1, 1, 1, 1, 1, 1, 0) + (1,) * 7)),
    ('search from the tail', dict(row=6, sel=0, pad=2, a=(1, 1, 1, 1, 1, 1, 0) + (1,) * 7)), ('search, empty list', dict(row=6, a=(1, 1, 1, 1, 1, 1, 0) + (1,) * 7, ids=())),
    ('search, tail id mismatch', dict(row=6, pad=7, a=(1, 1, 1, 1, 1, 1, 0) + (1,) * 7)), ('search past a taken car', dict(row=5, sel=3, cars=(0, 3, 0, 0))),
    ('search into 12 taken', dict(row=13, a=(1,) * 13 + (0,), subs=(0, 4, 0, 0))), ('search into 11 taken', dict(row=12, a=(1,) * 12 + (0, 1), subs=(0, 3, 4, 0), n=3)),
    ('row 12, A', dict(row=12, inp=1)), ('row 14 word, B', dict(row=14, inp=2)), ('left row 0', dict(row=0, ev=0x1000)), ('left row 12', dict(row=12, ev=0x1000)),
    ('left row 0 changed', dict(row=0, ev=0x1000, chg=1)), ('up row 3, sel walks to 0', dict(row=3, sel=1, pad=1, ev=0x400)),
    ('up row 3, no sel', dict(row=3, ev=0x400)), ('down row 10, no sel', dict(row=10, ev=0x800)), ('down, head id mismatch', dict(row=2, ev=0x800, pad=5)),
    ('down into 3, walk next', dict(row=2, sel=2, pad=0, ev=0x800)), ('up into 10 from 11, tail walk', dict(row=11, sel=0, pad=0, ev=0x400)),
]
for p in (0, 1):
    for c in CASES:
        note, kw = c[0], dict(c[1])
        cc = c[2] if len(c) > 2 else 1
        case('fe_pl_choose', 'fr_1200', [p], pokes=chpk(p=p, **kw), stubs=chst(cc), note='p %d %s' % (p, note))
# the three tests on their own
for p in (0, 1, 3):
    for cars in [(0, 0, 0, 0), (1, 1, 2, 1), (2, 3, 0, 1)]:
        for n in (0, 1, 3, 4):
            pk = chpk(p=p, n=n, cars=cars, subs=(3, 4, 3, 0))
            for obj in (0, CL, CL + 0x80, CL + 0x100):
                case('fe_pl_taken', 'fr_1200', [obj, 0, p], pokes=pk, note='p %d cars %s n %d obj %X' % (p, cars, n, obj))
            case('fe_pl_oth3', 'fr_1200', [0, p], pokes=pk, note='p %d n %d' % (p, n))
            case('fe_pl_oth4', 'fr_1200', [0, p], pokes=pk, note='p %d n %d' % (p, n))

# ---- leaving the players screen 0x803949CC, slot release 0x800D7DC4 / 0x800D7D40 ---------------
LVST = ['80090254/1', '800DC720/1', '800D7DC4', '800B358C/1', '800B557C', '800A5A40', '800A5B3C']
def lvpk(n=2, hp='mixed', ui=(0x807F5000, 0, 0x807F5010, 0), snd=0x807F5100):
    pk = [(0x8014A108, 2, n), (0x803B5ED8, 4, snd)] + [(0x803BAC08 + 4 * i, 4, ui[i]) for i in range(4)]
    for p in range(4):
        B = 0x803B470C + 0x580 * p
        pk += [(B + 0x40 * j + 4, 4, 0xFFFFFFFF if (hp == 'none' or (hp == 'mixed' and (j + p) % 3 == 0)) else 0x18000 + 0x10 * j + p) for j in range(22)]
    return pk
for dm in PL:
    case('fe_pl_leave', dm, stubs=LVST, note='real state')
for n, hp, snd in [(1, 'mixed', 0x807F5100), (2, 'all', 0), (4, 'mixed', 0x807F5100), (0, 'all', 0x807F5100), (3, 'none', 0)]:
    case('fe_pl_leave', 'fr_1200', pokes=lvpk(n=n, hp=hp, snd=snd), stubs=LVST, note='n %d handles %s sound %X' % (n, hp, snd))
def slpk(hp='mixed', snd=0x807F5200):
    pk = [(0x80113ED8, 4, snd), (0x80113ED4, 1, 7)] + [(0x8015418C + k, 1, 1) for k in range(4)] + [(0x8014A10C + k, 1, 2) for k in range(4)]
    for q in range(4):
        b = 0x80111998 + 0x440 * q
        pk += [(b + 0x40 * j + 4, 4, 0xFFFFFFFF if (hp == 'none' or (hp == 'mixed' and (j + q) % 2)) else 0x28000 + 0x10 * j + q) for j in range(17)]
        pk += [(0x80154618 + 4 * q, 4, 5)]
    return pk
for dm in PL:
    case('slots_rel', dm, stubs=['800D7D40/0', '800B358C/1'], note='real state, slots logged')
    case('slots_rel', dm, stubs=['80090088/3', '800B358C/1'], note='real state')
    for q in (0, 3, 0xFFFFFF01, 0x101):
        case('slot_rel', dm, [q], stubs=['80090088/3'], note='real state s4 %X' % q)
for hp, snd in [('mixed', 0x807F5200), ('all', 0), ('none', 0x807F5200)]:
    case('slots_rel', 'fr_1200', pokes=slpk(hp, snd), stubs=['80090088/3', '800B358C/1'], note='handles %s sound %X' % (hp, snd))
    for q in (0, 1, 2, 3):
        case('slot_rel', 'fr_1200', [q], pokes=slpk(hp, snd), stubs=['80090088/3'], note='handles %s s4 %d' % (hp, q))

# ---- SELECT MODE (boot_mode.c): handler 0x80399D10, set-up 0x803998C0, animation 0x803993EC,
# mode enabled 0x80399394. States: the emulator's SELECT MODE dump (fx:mode) and the players /
# car-select dumps (other overlay data, same image A).
MD_ = ['fx:mode', 'fx:players', 'fr_1200']
def menpk(n=1, rows=None, sel=0, conf=0, e=1, state=0x40, ed=0, setup=1, link=0, active=1, snap=0):
    pk = [(0x8014A108, 2, n), (MSEL_, 4, sel & 0xFFFFFFFF), (0x803B46A0, 4, conf), (0x801174BC, 4, e), (0x801174B4, 4, state),
          (0x8015694C, 4, ed), (0x803B4678, 1, setup), (0x80157244, 1, link), (0x803B4634, 4, active), (0x803B4638, 4, snap)]
    if rows is not None:
        # (n 0: the row before the table is mode_rows, two bytes no code writes (zero in every state: not poked) and the mode_screenobj word)
        pk += [(0x803B4679 + n * 7 + j, 1, rows[j]) for j in range(7) if n != 0 or j not in (1, 2)]
    return pk
MSEL_ = 0x803B469C
def mcars(has8=1, hmix=0, snd=0x807F5300):
    # every player's car a fake object (the ROM dereferences P+0x48 unconditionally); mode object handles
    pk = [(0x8014A118 + 0x4C * i + 0x48, 4, OBJ[i]) for i in range(4)] + [(0x803B467C, 4, snd)]
    for i in range(4):
        pk += objs(i, rid=i, has8=has8)
    pk += [(0x803B42F4 + 0x40 * k + 4, 4, (0x200 + k) if (hmix and k % 2) else 0xFFFFFFFF) for k in range(7)]
    return pk
for dm in MD_:
    for it in range(7):
        for un in (0, 1):
            case('fe_mode_en', dm, [it], stubs=['800F7644:%X/1' % un], note='real state item %d unlock %d' % (it, un))
for n in (1, 2, 4):
    for it in (0, 5, 6):
        case('fe_mode_en', 'fx:mode', [it], pokes=menpk(n=n, rows=(1, 0, 1, 0, 1, 1, 0)), stubs=['800F7644:1/1'], note='n %d item %d' % (n, it))
MODEST = lambda a361c=0, un=1: ['803998C0', '800F7644:%X/1' % un, '803993EC', '800B5FC4/1', '800B5F4C/1', '800A361C:%X/1' % a361c, '80090254/1',
                                 '800B358C/1', '800B557C', '800B5570/1']
case('fe_mode', 'fx:mode', stubs=MODEST(), note='real state')   # (players / car states: player 2's car NULL, the ROM faults)
R5 = (1, 1, 1, 1, 1, 1, 1)
for note, kw, extra in [
        ('A on 0', dict(ed=1, sel=0, rows=R5), {}), ('B on 4', dict(ed=2, sel=4, rows=R5), {}), ('A on circuit', dict(ed=1, sel=3, rows=R5), {}),
        ('A on 6', dict(ed=1, sel=6, rows=R5), {}), ('start', dict(ed=4, sel=2, rows=R5), {}), ('up from 0 wraps', dict(ed=0x400, sel=0, rows=R5), {}),
        ('up skips disabled', dict(ed=0x400, sel=3, rows=(1, 0, 0, 1, 1, 0, 1)), {}), ('down from 6 wraps', dict(ed=0x800, sel=6, rows=R5), {}),
        ('down skips disabled', dict(ed=0x800, sel=0, rows=(1, 0, 0, 1, 1, 0, 1)), {}), ('sel disabled moves', dict(sel=1, rows=(1, 0, 0, 1, 1, 0, 1)), {}),
        ('sel 6 disabled wraps', dict(sel=6, rows=(0, 1, 0, 0, 0, 0, 0)), {}), ('obstacle locked', dict(sel=5, ed=0x800, rows=R5), dict(un=0)),
        ('pad lost', dict(rows=R5), dict(a361c=1)), ('link', dict(rows=R5, link=1), {}), ('confirm 1 pending', dict(conf=1, sel=2, rows=R5), {}),
        ('confirm 1 sel 9', dict(conf=1, sel=9, rows=R5), {}), ('confirm 2', dict(conf=2, rows=R5), {}), ('confirm 3', dict(conf=3, rows=R5), {}),
        ('not set up', dict(setup=0, rows=R5), {}), ('entered from 0x80', dict(e=0x80, rows=R5), {}), ('entered from 0x4000', dict(e=0x4000, rows=R5), {}),
        ('entered from itself', dict(e=0x40, rows=R5), {}), ('A + up', dict(ed=0x401, sel=2, rows=R5), {}), ('up + down', dict(ed=0xC00, sel=2, rows=R5), {})]:
    for n in (1, 2):
        case('fe_mode', 'fx:mode', pokes=menpk(n=n, **kw) + mcars(has8=n - 1, hmix=n - 1, snd=0 if n == 1 else 0x807F5300),
             stubs=MODEST(**extra), note='%s n %d' % (note, n))
case('fe_mode', 'fx:mode', pokes=menpk(n=0, rows=R5, conf=1, sel=1) + mcars(), stubs=MODEST(), note='no players, confirm')
case('fe_mode', 'fx:mode', pokes=menpk(n=3, rows=R5) + mcars(hmix=1), stubs=MODEST(a361c=1), note='pad lost, handles mixed')
case('fe_mode', 'fx:mode', pokes=menpk(n=3, rows=R5) + mcars(hmix=1, snd=0), stubs=MODEST(a361c=1), note='pad lost, no sound')
# (0x8039A118: confirm 1 with the selection >= 7 cannot happen: the enabled-mode search runs first)
case('fe_mode', 'fx:mode', pokes=menpk(n=2, rows=R5, link=1) + mcars(hmix=1), stubs=MODEST(), note='link, handles mixed')
MSST = ['80007C68/3', '80092E2C:807F2100/4', '8008E398:12345/4', '8008E06C/2', '800B24EC:807F2200/6', '8008D870/3', '800B5898/2fx', '8008B32C/3',
        '800B5940/2fx', '800B55FC/1', '800B8374', '800B82C8', '800B37E8:66/4', '800B6138']
for dm in MD_:
    for v in (0, 1, 3, 6, 7, 0xFFFFFFFF):
        case('fe_mode_setup', dm, stubs=MSST + ['800CDED8:%X/1' % v], note='real state, car mode %X' % v)
for hp in ('all', 'none', 'odd'):
    pk = [(0x803B42F4 + 0x40 * k + 4, 4, 0xFFFFFFFF if (hp == 'all' or (hp == 'odd' and k % 2)) else 0x100 + k) for k in range(13)]
    pk += [(0x803B42F4 + 0x40 * k, 4, k % 3) for k in range(13)] + [(0x80140BDC, 1, 2)]
    case('fe_mode_setup', 'fx:mode', pokes=pk, stubs=MSST + ['800CDED8:2/1'], note='handles %s' % hp)
MAST = ['800B5898/2fx', '800B24EC:807F2200/6', '8008D870/3', '8008AE8C/3', '8008B0D8/3', '800F7644:1/1', '8008D6B0/2', '800B5940/2fx', '8008B32C/3']
for dm in MD_:
    case('fe_mode_anim', dm, stubs=MAST, note='real state')
def anpk(sel=0, hl=None, snap=0, dt=1 / 30.0, spd=200.0, rows=R5, active=1, by=None, rot=None):
    pk = menpk(sel=sel, snap=snap, active=active, rows=rows) + [(0x8002EB94, 4, F32(dt)), (0x803BAC18, 4, F32(spd))]
    if hl is not None:
        pk += [(0x803B42F4 + 0x40 * k + 8, 4, F32(hl[k])) for k in range(7)]
    if by is not None:
        pk += [(0x803B42F4 + 0x40 * k + 0x34, 4, F32(by[k])) for k in range(7)] + [(0x803B44E8, 4, F32(by[7]))]
    if rot is not None:
        pk += [(0x803B42F4 + 0x1C8, 4, F32(rot))]
    return pk
for note, kw in [('snap', dict(snap=1)), ('not active', dict(active=0)), ('easing', dict(sel=2, hl=[0.0, 0.5, 1.0, 3.0, 0.2, 0.0, 2.0])),
                 ('eased past', dict(sel=0, hl=[9.0, -1.0, 0.0, 0.0, 0.0, 0.0, 0.0])), ('snap with highlights', dict(sel=4, snap=1, hl=[1, 1, 1, 1, 1, 1, 1])),
                 ('y follow up', dict(sel=1, by=[-500, -500, -500, -500, -500, -500, -500, -500])), ('y follow down', dict(sel=5, by=[900] * 8)),
                 ('y within a step', dict(sel=3, by=[None] * 0 + [0.0] * 8, dt=10.0)), ('rows disabled', dict(sel=3, rows=(0, 1, 0, 1, 0, 1, 0))),
                 ('fast bar', dict(sel=6, spd=1.0, by=[0, 0, 0, 0, 0, 0, 0, -3000])), ('slow speed clamp', dict(sel=0, spd=0.0, by=[0, 0, 0, 0, 0, 0, 0, 5000])),
                 ('bar wraps', dict(rot=1e6)), ('sel 9 (none)', dict(sel=9))]:
    case('fe_mode_anim', 'fx:mode', pokes=anpk(**kw), stubs=MAST, note=note)

# mutation audit (batch 8): stale values in the words the set-up / animation overwrite, a set-up word
# with only its high byte set
case('fe_mode_setup', 'fx:mode', pokes=[(0x803B42F4 + 0x330, 4, F32(5.0)), (0x803B46A0, 4, 7), (0x803B469C, 4, 0x55), (0x803B4634, 4, 9),
                                        (0x803B4638, 4, 9)], stubs=MSST + ['800CDED8:2/1'], note='stale set-up words')
stale = [(0x803B42F4 + 0x40 * k + 0x30, 4, F32(-777.0)) for k in range(7)] + [(0x803B42F4 + 0x40 * k + 0x38, 4, F32(999.0)) for k in range(7)]
stale += [(0x803B42F4 + 0x1F0, 4, F32(-55.0)), (0x803B42F4 + 0x1F8, 4, F32(66.0))]
case('fe_mode_anim', 'fx:mode', pokes=anpk(sel=2) + stale, stubs=MAST, note='stale positions')
case('fe_mode_anim', 'fx:mode', pokes=anpk(sel=2, active=0x01000000) + stale, stubs=MAST, note='active word high byte only')
case('fe_mode_anim', 'fx:mode', pokes=anpk(sel=2, active=0x100), stubs=MAST, note='active word second byte only')

# mutation audit (batch 8, boot_players.c): stale values in every word the players-screen functions
# overwrite with a value the archived states already hold (layout floats, per-player bytes / s16 /
# words, the confirm request, the slot words), so a deleted store shows
STALE_L = [(0x803B5D0C + 4 * j, 4, F32(-3.5 - j)) for j in range(8)] + [(0x80151AD0, 2, 9), (0x803B5ED4, 4, 5), (0x803B5ED0, 1, 0x77)]
for n in (1, 2, 3):
    case('fe_pl_setup', 'fr_1200', pokes=plpk(n=n, cars=[OBJ[0], 0, OBJ[2], OBJ[3]]) + [(0x803B5CFC + n * 0x60, 4, 0xB4)] + STALE_L,
         stubs=psst(0xE), note='stale layout words n %d' % n)
STALE_P = []
for i in range(4):
    STALE_P += [(0x803BACD0 + 2 * i, 2, 0x1234), (0x803BACD8 + 2 * i, 2, 0x5678), (0x803BADCC + i, 1, 9), (0x803BADD0 + i, 1, 9),
                (0x803BADD4 + i, 1, 9), (0x803BADB8 + i, 1, 9), (0x803BADC8 + i, 1, 9), (0x803BA868 + 4 * i, 4, 7)]
for p_ in (0, 2):
    for k in (0, 3, 4):
        case('fe_pl_enter', 'fr_1200', [p_, k], pokes=plpk(n=4, cars=OBJ) + STALE_P + [(0x803BAD80 + 4 * p_, 4, 5)], stubs=ENST,
             note='stale per-player words p %d k %d' % (p_, k))
for p_ in (0, 1):
    case('fe_pl_rows', 'fr_1200', [0, p_], pokes=rows(sub=(4, 0, 0, 0)) + [(0x803BAD00 + 14 * p_ + j, 1, 0x5A) for j in range(14)]
         + [(0x803BAD40 + 14 * p_ + j, 1, 0x5A) for j in range(14)], note='stale row flags p %d' % p_)
case('fe_pl_leave', 'fr_1200', pokes=lvpk(n=2) + [(0x803BA868 + 4 * i, 4, 3) for i in range(4)] + [(0x80154188, 4, 1), (0x80151AD0, 2, 7), (0x803B5ED0, 1, 3)],
     stubs=LVST, note='stale leave words')
case('slots_rel', 'fr_1200', pokes=slpk('mixed', 0x807F5200) + [(0x80154618 + 4 * q, 4, 0x99) for q in range(4)], stubs=['80090088/3', '800B358C/1'],
     note='stale slot words')
case('fe_pl_pads', 'fr_1200', pokes=pads(present=(0, 1, 0, 1)) + [(0x803BAC68 + 4 * k, 4, 0x33) for k in range(4)], stubs=pdst(), note='stale busy words')
for p_ in (0, 1):
    case('fe_pl_choose', 'fr_1200', [p_], pokes=chpk(p=p_, row=2, ev=0x400, chg=5) + [(0x803BAC80 + 4 * p_, 4, 0x807F0F00)], stubs=chst(),
         note='p %d stale changed byte / selection, up' % p_)
    case('fe_pl_choose', 'fr_1200', [p_], pokes=chpk(p=p_, row=13, ev=0x800, chg=5), stubs=chst(), note='p %d stale changed byte, down from 13' % p_)
    case('fe_pl_choose', 'fr_1200', [p_], pokes=chpk(p=p_, row=0, inp=1) + [(0x8014A118 + 0x4C * p_ + 0x48, 4, 0x807F0E00)], stubs=chst(),
         note='p %d A on 0, stale car' % p_)
    case('fe_pl_choose', 'fr_1200', [p_], pokes=chpk(p=p_, row=12, inp=2) + [(0x803BADC8 + p_, 1, 7)], stubs=chst(), note='p %d row 12 B, stale 0x803BADC8' % p_)
# ---- batch 15: the thread bodies and the boot spine ---------------------------------------
# They never return: each case ends at stop=ADDR:N (both sides halt at the N-th arrival at ADDR; the 8 MB and the
# call log are compared there). Message queues get real messages and the ROM osRecvMesg runs (as pad_read);
# the halt comes before a receive on an empty queue would block. Fake message targets / buffers: 0x807F2000..
THD = ['c1', 'a1', 'rdram_race']
TAIL = 0x8002C3D0                                            # __osThreadTail (an empty thread queue)
OSI, PIRD, MKQ, CRT, STRT, SPRI = '80007E80', '800081D0:0/2', '80006A00/3', '80006F30/6', '80007080/1', '80008380/2'
FPCSR, RECV_, SEND_ = '800049F0/1', '80007270', '800075E0/3'


def mq(q, msgs, buf, cnt=8, first=0):
    """a message queue at q holding msgs (words) in buffer buf (cnt slots, the first at index first)"""
    p = [(q + 0, 4, TAIL), (q + 4, 4, TAIL), (q + 8, 4, len(msgs)), (q + 0xC, 4, first), (q + 0x10, 4, cnt), (q + 0x14, 4, buf)]
    return p + [(buf + 4 * ((first + i) % cnt), 4, m) for i, m in enumerate(msgs)]


# 0x80000400 entry: clear .bss 0x8002E8E0 .. +0x58170, sp = 0x80086A50, jump boot_main (a0 from the IPL3: 0)
for dm in THD:
    case('th_entry', dm, stop='800020F0/1', note='clear .bss, jump boot_main')
    case('th_entry', dm, pokes=[(0x8002E8DC, 4, 0x11111111), (0x8002E8E0, 4, 0x22222222), (0x8002E8E4, 4, 0x33333333),
                                (0x80086A48, 4, 0x44444444), (0x80086A4C, 4, 0x55555555), (0x80086A50, 4, 0x66666666)],
         stop='800020F0/1', note='both .bss edges and the words outside them non-zero')
# 0x800020F0 boot_main: osInitialize, 16 PI reads of 0x00FFB000.., the idle thread (id 1, pri 2), start it
for dm in THD:
    for a0 in (0, 0x12345678):
        case('th_boot_main', dm, [a0], stubs=[OSI, PIRD, CRT, STRT], note='a0 %X' % a0)
    case('th_boot_main', dm, [0x55], stubs=[OSI, PIRD, CRT, STRT], stop='80007080/1', note='halt at osStartThread')
# 0x800021A4 idle thread: PI manager, own priority 0, the main thread (id 6, pri 4), start it, then `b .`
for dm in THD:
    for a0 in (0, 0xCAFE):
        case('th_idle', dm, [a0], stubs=['80008210/4', SPRI, CRT], stop='80007080/1', note='arg %X, halt at osStartThread' % a0)
# 0x80002238 main thread: queues, scheduler, code image, loader / sim / game threads, wait for message 0xABE,
# audio start, then frame_event_dispatch forever (halt at its 2nd call)
MQM = 0x8002ECF8
M_ABE, M_OTHER = 0x807F2000, 0x807F2010
MAIN_ST = [FPCSR, MKQ, '80000450/5', '80008460/2', '800084E0/2', '80006814:4000/3', '80008590/2', '800005D4/3', CRT, SEND_,
           STRT, '800EEA7C', '800A4934', '800A48C8', '800EE5DC']
for dm in THD:
    for skip in (0, 1):
        for msgs, what in (([M_ABE], '0xABE first'), ([M_OTHER, M_ABE], 'another message, then 0xABE'),
                           ([M_OTHER, M_OTHER, M_ABE], 'two others, then 0xABE')):
            case('th_main', dm, [0x77], pokes=mq(MQM, msgs, 0x807F2100) + [(M_ABE, 2, 0xABE), (M_OTHER, 2, 0xABD),
                                                                            (0x8002B028, 1, skip), (0x80035472, 1, 9)],
                 stubs=MAIN_ST, stop='800EE5DC:2', note='skip game thread start %d, %s' % (skip, what))
    case('th_main', dm, [0], pokes=mq(MQM, [M_ABE], 0x807F2100) + [(M_ABE, 2, 0xABE), (0x80000300, 4, 0)],
         stubs=MAIN_ST, stop='800EE5DC:3', note='PAL tv type (VI mode 14), third trigger call')
    case('th_main', dm, [0], pokes=mq(MQM, [M_ABE], 0x807F2100) + [(M_ABE, 2, 0xABE), (0x80000300, 4, 2)],
         stubs=MAIN_ST, stop='800EE5DC:2', note='MPAL tv type (VI mode 28)')
    case('th_main', dm, [0], pokes=mq(MQM, [M_OTHER], 0x807F2100) + [(M_OTHER, 2, 0xABD)],
         stubs=MAIN_ST, stop=RECV_ + ':2/3', note='no 0xABE: halt at the next receive')
# 0x800024FC game thread: FPU mode, then game_loop forever
for dm in THD:
    for n in (1, 2, 3):
        case('th_game', dm, [0x99 + n], stubs=[FPCSR, '800FD464:%X' % n], stop='800FD464:%d' % n, note='halt at game_loop call %d' % n)
# 0x800AC75C loader thread: queue, priority, then for each request: receive, resource_load(*0x801569AC), signal 0x80035440
LQ = 0x80156BB0
for dm in THD:
    for k in (1, 2, 3):
        case('th_loader', dm, [0x10 + k], pokes=mq(LQ, [0x1000 + i for i in range(k)], 0x807F2200) + [(0x801569AC, 4, 0x807F2300 + k)],
             stubs=[MKQ, SPRI, '80097164/0p', SEND_], stop=RECV_ + ':%d/3' % (k + 1), note='%d requests, halt at the next receive' % k)
    case('th_loader', dm, [0], pokes=mq(LQ, [0x2000], 0x807F2200) + [(0x801569AC, 4, 0x807F2310)],
         stubs=[MKQ, SPRI, '80097164/0p', SEND_], stop='800075E0', note='halt at the done signal')
# 0x800E7808 sim thread: per retrace message drain the queue, read the pads, step the race when 0x801525F0 is set
SQ = 0x8017A498
SIM_ST = [FPCSR, MKQ, '800E7710', '800E762C/1', '800005D4/3', '800E6AF8']
for dm in THD:
    for k in (1, 2, 4):
        for pr, flag in ((0, 0), (1, 0), (1, 1)):
            st = SIM_ST + ['800E73D8:%X' % pr + ('@801525F0.2=1' if flag else '')]
            case('th_sim', dm, [0x40 + k], pokes=mq(SQ, [0x29A] * k, 0x807F2400) + [(0x801525F0, 2, 0x55)], stubs=st,
                 stop=RECV_ + ':%d/3' % (k + 2), note='%d messages, pad_read %d, sim flag %d' % (k, pr, flag))
# 0x8000063C __scMain: receive, dispatch 0x29A retrace / 0x29B SP / 0x29C DP / 0x29D pre-NMI / 0x29E command, others ignored
SCQ = SC + 0x40
CL1, CL2 = 0x807F2600, 0x807F2610
SCM_ST = ['800073B0:1234', '80000880/1', '80000780/1', '80000950/1', '80000ACC/1', '80007440/3']
for dm in THD:
    for msgs, what in (([0x29A], 'retrace'), ([0x29B], 'SP done'), ([0x29C], 'DP done'), ([0x29D], 'pre-NMI, two clients'),
                       ([0x29E], 'command'), ([0x299, 0x29F, 0x2A0, 0], 'out of range'), ([0x29A, 0x29B, 0x29C, 0x29D, 0x29E], 'all five')):
        case('th_sc_main', dm, [SC], pokes=mq(SCQ, msgs, 0x807F2500) + [(SC + 0x260, 4, CL1), (CL1, 4, CL2), (CL1 + 4, 4, 0x807F2700),
                                                                         (CL2, 4, 0), (CL2 + 4, 4, 0x807F2720)],
             stubs=SCM_ST, stop=RECV_ + ':%d/3' % (len(msgs) + 1), note=what)
    case('th_sc_main', dm, [SC], pokes=mq(SCQ, [0x29D], 0x807F2500) + [(SC + 0x260, 4, 0)], stubs=SCM_ST, stop=RECV_ + ':2/3',
         note='pre-NMI, no client')

# batch 15 final lane F: 0x803968C0 fe_players_name (player in s3), the players-screen name entry, on the
# three real players-screen dumps with the player's pad / pad status, edge word (+0xC), button word (+4), cursor
# (0x803BACD0[p]), name length (0x803BACD8[p]) and name (0x803BAC98 + 13 p) designed. Callees stubbed with their
# arguments logged as the fe_pl_choose lines do (sounds, 0x80394B00 (s0, s1), 0x80394564 (a1), the pad scan
# 0x80394834, the object maker 0x800CD104 (pad, name) answering V).
def nmst(v=0x807F0E00):
    return ['800B5FC4/1', '800B5F88/1', '800B5F4C/1', '80394564/2x', '80394B00/0ab', '80394834/0', '800CD104:%X/2' % v]
def nmpk(p=0, c=0, st=0, oth=0, ev=0, inp=0, cur=0, ln=0, nm=b'', n=2, subs=(3, 3, 3, 3), pads=(0, 0, 0, 0)):
    q = [(0x8014A108, 2, n), (0x803BADBC + p, 1, c & 0xFF), (0x803BAC20 + 4 * (c & 3), 4, st & 0xFFFFFFFF), (0x803BAC68 + 4 * (c & 3), 4, oth),
         (0x8014A118 + 0x4C * p + 0xC, 4, ev), (0x8014A118 + 0x4C * p + 4, 4, inp), (0x803BACD0 + 2 * p, 2, cur & 0xFFFF),
         (0x803BACD8 + 2 * p, 2, ln & 0xFFFF)]
    q += [(0x803BADBC + k, 1, pads[k]) for k in range(4) if k != p] + [(0x803BAD80 + 4 * k, 4, subs[k]) for k in range(4)]
    b = (nm + b'\0' * 13)[:13]
    q += [(0x803BAC98 + 13 * p + i, 1, b[i]) for i in range(13)]
    return q
for dm in PL:
    case('fe_pl_name', dm, [0], stubs=nmst(), note='fF: real state')
for p in (0, 1):
    for ev in (0x400, 0x800, 0x1000, 0x2000, 0x3C00, 0):
        for cur in (-1, -2, -3, 0, 2, 3, 5, 6, 8, 9, 17, 18, 26, 44, 45, 47, 48, 50, 51, 53, -4):
            case('fe_pl_name', 'fr_1200', [p], pokes=nmpk(p=p, ev=ev, cur=cur, ln=3, nm=b'ABC'), stubs=nmst(), note='fF: p %d edge %X cursor %d' % (p, ev, cur))
    for st, oth in ((-1, 0), (0, 1), (5, 0)):
        case('fe_pl_name', 'fr_1200', [p], pokes=nmpk(p=p, st=st, oth=oth, ev=0x400, cur=4, ln=3, nm=b'ABC'), stubs=nmst(), note='fF: p %d pad status %d other %d' % (p, st, oth))
    for inp, cur, ln, nm in ((1, 5, 3, b'ABC'), (2, 5, 3, b'ABC'), (2, 5, 11, b'ABCDEFGHIJK'), (2, 5, 12, b'ABCDEFGHIJKL'), (2, -3, 0, b''),
                             (2, -3, 4, b'ABCD'), (2, -2, 3, b'ABC'), (2, -2, 0, b''), (4, 0, 3, b'ABC'), (4, 0, 0, b''), (8, 0, 3, b'ABC'),
                             (2, 53, 7, b'X'), (3, 9, 2, b'AB')):
        case('fe_pl_name', 'fr_1200', [p], pokes=nmpk(p=p, inp=inp, cur=cur, ln=ln, nm=nm), stubs=nmst(), note='fF: p %d button %X cursor %d len %d' % (p, inp, cur, ln))
    # END: trailing spaces stripped, empty name, the object maker answering 0 / an object; other players on the pad
    for ln, nm, v, subs, pads in ((5, b'AB   ', 0x807F0E00, (3, 3, 3, 3), (0, 0, 1, 0)), (3, b'ABC', 0, (3, 3, 3, 3), (0, 0, 0, 0)),
                                  (2, b'  ', 0x807F0E00, (3, 3, 3, 3), (0, 0, 0, 0)), (0, b'', 0x807F0E00, (3, 3, 3, 3), (0, 0, 0, 0)),
                                  (3, b'ABC', 0x807F0E00, (3, 2, 10, 11), (0, 0, 0, 0)), (3, b'ABC', 0x807F0E00, (5, 9, 3, 3), (1, 0, 0, 1)),
                                  (4, b'A B ', 0x807F0E00, (3, 3, 3, 3), (0, 0, 0, 0))):
        for n in (2, 4):
            case('fe_pl_name', 'fr_1200', [p], pokes=nmpk(p=p, inp=2, cur=-1, ln=ln, nm=nm, n=n, subs=subs, pads=pads), stubs=nmst(v),
                 note='fF: p %d END len %d obj %X players %d subs %s' % (p, ln, v, n, subs))
    case('fe_pl_name', 'fr_1200', [p], pokes=nmpk(p=p, inp=1, cur=7, ln=3, nm=b'ABC'), stubs=nmst(), note='fF: p %d button 1 (to END)' % p)

# batch 15 final lane F: 0x80395E8C fe_players_car (player in s0), sub-state 4 (the car choice of the pad):
# the designed car-object list of the fe_pl_choose lines (clist: objects of pads ids), the row 0x803BADC8[p], the
# enable bytes 0x803BAD00 + 14 p, the chosen object 0x803BAC80[p], the dialog / pending / answer flags
# 0x803BADD4 / CC / D0[p], buttons (+4) and edges (+0xC); 0x80395E24 (taken) and the string copy run as ROM code,
# 0x800CD058 (object release) and the pad scan stubbed with their arguments logged.
def cast():
    return ['800B5FC4/1', '800B5F88/1', '800B5F4C/1', '80394564/2x', '80394B00/0ab', '80394834/0', '800CD058/1']
def capk(p=0, pad=0, st=1, row=4, en=(1,) * 14, sel=1, ids=(0, 1, 0, 2, 0), inp=0, ev=0, dlg=0, pend=0, ans=0, n=2,
         subs=(4, 4, 4, 4), pads=(0, 1, 0, 0), osel=(0, 0, 0, 0)):
    pk, nodes = clist(ids)
    pk += [(0x8014A108, 2, n), (0x803BADBC + p, 1, pad & 0xFF), (0x803BAC20 + 4 * (pad & 3), 4, st & 0xFFFFFFFF),
           (0x803BADC8 + p, 1, row & 0xFF), (0x803BAC80 + 4 * p, 4, nodes[sel - 1] if sel else 0),
           (0x8014A118 + 0x4C * p + 4, 4, inp), (0x8014A118 + 0x4C * p + 0xC, 4, ev),
           (0x803BADD4 + p, 1, dlg & 0xFF), (0x803BADCC + p, 1, pend & 0xFF), (0x803BADD0 + p, 1, ans & 0xFF)]
    pk += [(0x803BAD00 + 14 * p + j, 1, en[j]) for j in range(14)] + [(0x803BAD80 + 4 * q, 4, subs[q]) for q in range(4)]
    pk += [(0x803BADBC + q, 1, pads[q]) for q in range(4) if q != p]
    pk += [(0x803BAC80 + 4 * q, 4, nodes[osel[q] - 1] if osel[q] else 0) for q in range(4) if q != p]
    pk += [(0x8014A118 + 0x4C * q + 0x48, 4, nodes[osel[q] - 1] if osel[q] else 0) for q in range(4) if q != p]   # 0x80395E24 reads +0x48
    pk += [(nd + 0x24, 4, 0x43415200 + i) for i, nd in enumerate(nodes)]
    return pk
for dm in PL:
    case('fe_pl_car', dm, [0], stubs=cast(), note='fF: real state')
OFF = (1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1)
for p in (0, 1):
    oth = {0: 1, 1: 0}[p]
    def cc_(note, **kw):
        osel = [0, 0, 0, 0]
        if 'taken' in kw:
            osel[oth] = kw.pop('taken')
        case('fe_pl_car', 'fr_1200', [p], pokes=capk(p=p, osel=osel, **kw), stubs=cast(), note='fF: p %d %s' % (p, note))
    # entry: pad status, row disabled / taken -> the forward search (car rows walk the pad's objects)
    for st in (0, -1, 1):
        cc_('pad status %d' % st, st=st)
    cc_('row 4 free', row=4, sel=1)
    cc_('row 4 taken by the other player', row=4, sel=1, taken=1)
    cc_('row 4 taken, no other object of the pad', row=4, sel=1, taken=1, ids=(0, 1, 1, 2, 1))
    cc_('row 1 disabled', row=1, en=(1, 0) + (1,) * 12)
    cc_('row 13 disabled, wrap', row=13, en=(1,) * 13 + (0,))
    cc_('every row disabled', row=5, en=(0,) * 14)
    cc_('rows 3..10 off, row 2 disabled', row=2, en=(1, 1, 0) + (0,) * 8 + (1, 1, 1))
    cc_('row 2 disabled, car rows, no current object', row=2, en=(1, 1, 0) + (1,) * 11, sel=0)
    cc_('row 2 disabled, car rows, empty list', row=2, en=(1, 1, 0) + (1,) * 11, sel=0, ids=())
    cc_('row 2 disabled, car rows, list of other pads', row=2, en=(1, 1, 0) + (1,) * 11, sel=0, ids=(2, 1, 3))
    cc_('row 2 disabled, current is last', row=2, en=(1, 1, 0) + (1,) * 11, sel=5)
    # buttons
    for inp in (1, 2, 4, 8, 3):
        for dlg, pend, ans in ((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 1, 1), (1, 1, 1)):
            for row in (4, 1):
                cc_('button %X dlg %d pend %d ans %d row %d' % (inp, dlg, pend, ans, row), inp=inp, dlg=dlg, pend=pend, ans=ans, row=row)
    # YES on a name: object still in the list / gone (others of the pad back to 1)
    for gone, subs, pads, n in ((0, (4, 4, 4, 4), (0, 1, 0, 0), 2), (1, (4, 5, 2, 11), (0, 0, 0, 0), 4), (1, (3, 10, 3, 3), (0, 0, 1, 0), 4),
                                (1, (4, 4, 4, 4), (0, 0, 0, 0), 1)):
        pk = capk(p=p, inp=2, pend=1, ans=1, sel=1, subs=subs, pads=pads, n=n) + ([(0x8012E6E0, 4, 0)] if gone else [])
        case('fe_pl_car', 'fr_1200', [p], pokes=pk, stubs=cast(), note='fF: p %d YES, object gone %d subs %s players %d' % (p, gone, subs, n))
    # walks: from a current object with later objects of the pad / other pads, the head search past other pads
    for sel in (1, 2, 3):
        for ids in ((0, 1, 0, 2, 0), (0, 1, 2, 3, 1), (1, 0, 2, 0, 0)):
            cc_('row 2 disabled, sel %d ids %s' % (sel, ids), row=2, en=(1, 1, 0) + (1,) * 11, sel=sel, ids=ids)
            cc_('row 3 taken, sel %d ids %s' % (sel, ids), row=3, sel=sel, ids=ids, taken=sel)
    cc_('row 2 disabled, head search past other pads', row=2, en=(1, 1, 0) + (1,) * 11, sel=0, ids=(1, 2, 0, 3))
    cc_('row 2 disabled, all car objects taken', row=2, en=(1, 1, 0) + (1,) * 11, sel=0, ids=(0,), taken=1)
    for sel in (2, 3, 5):
        cc_('YES, object %d still listed' % sel, inp=2, pend=1, ans=1, sel=sel)
    cc_('YES, object gone, no players', inp=2, pend=1, ans=1, sel=1, n=0)
    for row in (11, 12, 13, 0, 2):
        cc_('button 2 row %d' % row, inp=2, row=row)
    for ev in (0x400, 0x800):
        for row, sel, ids in ((4, 1, (0, 1, 0, 2, 0)), (5, 3, (1, 0, 2, 0, 0)), (9, 0, (1, 2, 0)), (3, 1, (0, 0)), (10, 2, (0, 0)), (4, 0, (1, 2, 0, 3))):
            for tk in (0, 1, 2):
                cc_('edge %X row %d sel %d ids %s taken %d' % (ev, row, sel, ids, tk), ev=ev, row=row, sel=sel, ids=ids, taken=tk)
    # edges
    for ev in (0x2000, 0x1000, 0x3000):
        for dlg, pend, ans, row, pad in ((1, 0, 0, 1, 0), (0, 1, 0, 1, 0), (0, 1, 1, 1, 0), (0, 0, 0, 1, 0), (0, 0, 0, 1, 3), (0, 0, 0, 4, 0)):
            cc_('edge %X dlg %d pend %d ans %d row %d pad %d' % (ev, dlg, pend, ans, row, pad), ev=ev, dlg=dlg, pend=pend, ans=ans, row=row, pad=pad)
    for ev in (0x400, 0x800, 0xC00):
        for row in (0, 1, 2, 3, 4, 9, 10, 11, 13):
            for sel in (1, 3, 5, 0):
                cc_('edge %X row %d sel %d' % (ev, row, sel), ev=ev, row=row, sel=sel)
        cc_('edge %X dialog' % ev, ev=ev, dlg=1)
        cc_('edge %X pending' % ev, ev=ev, pend=1)
        cc_('edge %X row 4, car rows off' % ev, ev=ev, row=4, en=OFF)
        cc_('edge %X row 3, others taken' % ev, ev=ev, row=3, sel=3, taken=1)
        cc_('edge %X row 10, list of other pads' % ev, ev=ev, row=10, sel=0, ids=(2, 1, 3))
        cc_('edge %X row 4, empty list' % ev, ev=ev, row=4, sel=0, ids=())
        cc_('edge %X row 6, every row disabled but 6' % ev, ev=ev, row=6, en=(0,) * 6 + (1,) + (0,) * 7, sel=3)

# batch 13:  V2 needs contexts from >= 2 distinct dumps. The targets whose
# cases all used one dump get every case replayed on a second real dump (same pokes / args / stubs: the
# designed state lives in the poked words, the rest of RDRAM is the second dump's).
SECOND = {'c1': 'a1', 'fr_1200': 'menu_dl_p1', 'fx:mode': 'fx:players'}
ONE_DUMP = set()
_dumps = {}
for l in out:
    _dumps.setdefault(l.split()[0], set()).add(l.split()[1])
for fn_, ds_ in _dumps.items():
    if len(ds_) == 1:
        ONE_DUMP.add(fn_)
for l in list(out):
    fn_, dm_ = l.split()[:2]
    if fn_ in ONE_DUMP:
        for k_, v_ in SECOND.items():
            if dm_ == d(k_):
                body_, _, note_ = l.partition('  # ')
                out.append(body_.replace(dm_, d(v_), 1) + '  # ' + (note_ + ', ' if note_ else '') + 'second dump %s (batch 13)' % v_)
print('# generated by game/boot/test/gen_cases_boot.py — do not edit')
print('\n'.join(out))
