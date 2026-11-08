#!/usr/bin/env python3
"""status.py — gamecore/wave2/vehicle/STATUS.md from the batch worklist, the
oracle report of the last test.sh run ($GC_BUILD_DIR/wave2-vehicle/final/
report.tsv), selection.json (candidate verdicts), test/cases.txt (contexts),
mutation.json (executed-line kill rates) and known_failures.txt."""
import json, os, re, subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
W2 = os.path.join(ROOT, 'gamecore/wave2/vehicle')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build'))
B = os.path.join(GCB, 'wave2-vehicle')

# hand-written notes for functions that have no validated port (why, exactly)
NOTES = {
    'func_800D816C': 'hand decompilation from the ROM (no C source existed; IPA $t2) - VACUOUS: the 4 emulator entry captures (pause session) all take the early-out (D_80154618[p] == 0); the active path is the per-player results/name-entry carousel, which needs a finished race (not reached by the scripted sessions)',
    'entity_ai_pathfind': 'UNTESTABLE as a returning call: it is the render thread entry (ra = 0x8000D298 thread exit), an endless osRecvMesg(gRenderSync) loop; the 1 entry capture faults at 0x80099358 on the stubbed (empty) message',
    'car_shadow_render': 'UNTESTABLE in mipsi: boot-time init (frame 0) that creates the scheduler threads and PI-DMAs + decompresses data; with osPiStartDma stubbed the decompressor runs on garbage and writes past 8 MB (REF fault at 0x80004D18)',
    'camera_play_script': 'VACUOUS: 3520 B; every capture (fixtures + 10 emulator entries, ~1.4 M calls seen) takes a path that writes nothing to RDRAM; its only candidate is an empty stub - needs a from-scratch decompilation plus a context that reaches the writing path',
    'camera_position_update': 'VACUOUS: battle-mode only (gTrackDataA == 6 && D_801613A8); every context just re-zeroes D_801613C0[16] (already zero)',
    'ghost_race_setup': 'VACUOUS: every direct/capos context writes nothing; ghost mode never entered by the scripted sessions',
    'drone_throttle_calc': 'no context: called only from func_800D91A0 on the first frame of the per-player results/name-entry screen (needs a finished race; the 40k-frame long session never finished one)',
    'stat_race_start': 'no context: no static caller (function table); never entered in the race/pause/long emulator sessions',
    'wheel_torque_apply': 'no context: no static caller and no pointer reference found; never entered in any emulator session',
    'func_8010DCFC': 'no context: reached only through pointer tables (0x80117808..); never entered in any emulator session',
    'AdjustSpeed': 'no context: callers draw_speedometer / draw_ui_element are never reached with it on any dump or session',
    'MaxPathZeroControls': 'no context: callers (menu_confirm_dialog, func_800CC040, func_800CD104) never reached in any session',
    'drone_set_catchup': 'no context: callers func_800C7EC8 / func_800C813C (HUD) never call it on any dump or session',
}


UPSTREAM = '''## Upstream fixes needed (outside this batch's paths; implemented here as pre/post-processing)

1. **gamecore/run_all.sh** globs `gamecore/*/test.sh` one level deep: `gamecore/wave2/<batch>/test.sh` is not
   picked up until a `gamecore/wave2/test.sh` runs every `gamecore/wave2/*/test.sh` (or run_all globs two levels).
2. **gamecore/ported/rt/oracle.c**: (a) captured calls replicate only the caller's outgoing stack words 4..11;
   -O3 IPA callees can take parameters in sp+0..12 (func_800E0050 reads sp+0, drone_throttle_calc sp+3) -> copy
   words 0..11; (b) no OS-stub case mode, so top-level per-frame functions (countdown, race state machine, ...)
   fault in mipsi on eret/cop0 and cannot be capture parents -> `capos`/`diros` + stub list (rt/w2_oracle.c);
   (c) a PASS where the ROM changed no byte and the function is void is reported as PASS: an empty stub passes
   (camera_play_script's only candidate is `{}` and passed 112/112) -> VACUOUS verdict + ref_changed column.
3. **tools/port/port.py**: same-file functions that HAVE a ROM address are embedded as static copies when not
   sliced; group files carry stand-in bodies for them (wrong behaviour) and m2c helpers the ROM inlined
   (entity_tick_main's LCG at 0x8009309C is a retail stub, its real body is inlined). tools/port2/vehicle/gen.py
   slices: only `static` bodies without a ROM address are kept; everything else is called through pp_call.
4. **tools/port/data/argmaps.txt**: new IPA maps found here (gamecore/wave2/vehicle/argmaps.txt) also matter to
   wave-1 ports that call these functions as ROM code: func_800E451C, func_800E4300, func_800E398C, func_800E56F8,
   func_800E0050 (sp+0), func_800D6160 (t0), func_800F1210 (s2), func_800F857C (s0), drone_throttle_calc (sp+0),
   entity_tick_main (s5,a0), camera_follow_path (a0,a1,a2,s0), MP_TargetSteerPos (s0,f20,f22).
5. **tools/port2/ui/emu/w2cap.c** (copied here as tools/port2/vehicle/emu/w2cap.c): `capture()` writes
   `gzwrite(g, buf, sizeof buf)` with `buf` a pointer, i.e. 8 bytes instead of the 8 MB RDRAM: every capture made
   with the current ui copy is a 28-byte .bin.gz that the oracle skips as "dump missing". Fixed here (0x800000).
   Effect mode (`e`) can pin the single tracker forever on an activation that never returns to its ra with the
   entry sp (tail-called IPA functions): fixed here with a 2-frame timeout. The null video plugin never runs the
   RDP, so W2_SHOT_EVERY screenshots are black after frame 0 (menus cannot be steered visually).
6. **gamecore/ported/rt/oracle.c** has no emulator-entry case mode: `entry`/`entryos` (full register file at a
   real function entry, stack moved to scratch) is implemented in rt/w2_oracle.c.
'''


def batch():
    out = []
    for l in open(os.path.join(ROOT, 'tools/port2/batches/vehicle.txt')):
        if l.startswith('#') or not l.strip():
            continue
        t = l.split()
        out.append((t[1], t[0], int(t[2])))
    return out


def main():
    rep = {}
    rp = os.path.join(B, 'final', 'report.tsv')
    if os.path.exists(rp):
        for l in open(rp).read().splitlines()[1:]:
            f = l.split('\t')
            rep[f[0]] = f
    sel = json.load(open(os.path.join(W2, 'selection.json')))
    mp = os.path.join(B, 'mutation.json')
    if not os.path.exists(mp):
        mp = os.path.join(W2, 'mutation.json')
    mut = json.load(open(mp)) if os.path.exists(mp) else {}
    if mp != os.path.join(W2, 'mutation.json'):
        json.dump(mut, open(os.path.join(W2, 'mutation.json'), 'w'), indent=1, sort_keys=True)
    known = {}
    for l in open(os.path.join(W2, 'known_failures.txt')):
        if l.strip() and not l.startswith('#'):
            known[l.split()[0]] = l.split(None, 1)[1].strip() if len(l.split(None, 1)) > 1 else ''
    ctx = {}
    for l in open(os.path.join(W2, 'test/cases.txt')):
        t = l.split()
        if not t or t[0].startswith('#'):
            continue
        d = ctx.setdefault(t[1], {'capture': 0, 'capos': 0, 'direct': 0, 'diros': 0, 'entry': 0, 'entryos': 0, 'dumps': set()})
        d[t[0]] = d.get(t[0], 0) + 1
        d['dumps'].add(t[2])
    rows, tally = [], {}
    for name, addr, size in batch():
        r = rep.get(name)
        s = sel.get(name, {})
        ch = s.get('chosen')
        ov = os.path.exists(os.path.join(W2, 'overrides', name + '.c'))
        if ov:
            src = 'override (hand)'
        elif ch:
            src = '%s `%s`' % (ch['kind'], ch['path'].replace('../tools/port2/vehicle/', 'tools/port2/vehicle/'))
        else:
            src = '-'
        verdict = r[3] if r else ('NOSOURCE' if not s.get('candidates') else
                                  (ch['verdict'] if ch and ch.get('verdict') in ('VACUOUS', 'UNTESTED') else 'UNTESTED'))
        if name in known and verdict == 'FAIL':
            verdict = 'KFAIL'
        tally[verdict] = tally.get(verdict, 0) + 1
        c = ctx.get(name)
        if c:
            cs = []
            for k in ('capture', 'capos', 'direct', 'diros', 'entry', 'entryos'):
                if c.get(k):
                    cs.append('%d %s' % (c[k], k))
            cstr = ', '.join(cs) + ' / %d dumps' % len(c['dumps'])
        else:
            cstr = 'none'
        diffs = ('%s/%s' % (r[4], r[5])) if r else '-'
        chg = r[13] if r and len(r) > 13 else ''
        m = mut.get(name)
        kr = ('%d/%d (%.0f%%) of %d exec lines' % (m['killed'], m['mutants'], 100.0 * m['killed'] / m['mutants'], m['executed_lines'])
              if m and m['mutants'] else '-')
        note = NOTES.get(name, '')
        if verdict == 'PASS' and chg == '0' and not note:
            note = 'evidence = return value only (the ROM wrote no RDRAM byte in any differential)'
        if verdict == 'VACUOUS':
            note = note or 'every captured/direct call left RDRAM unchanged and the function is void: no evidence'
        if verdict in ('FAIL', 'KFAIL'):
            note = known.get(name, r[12] if r else '')
        if verdict == 'UNTESTED' and not note:
            note = 'no context reaches it with real arguments (called via pointer / from states absent in every dump)' \
                if not c else 'every context INVALID (ROM faulted)'
        rows.append('| %s | %s | %d | %s | %s | %s | %s | %s | %s | %s |' % (
            name, addr, size, src, verdict, diffs, chg, cstr, kr, note))
    L = ['# gamecore/wave2/vehicle — STATUS', '',
         'GENERATED by `tools/port2/vehicle/status.py` — do not edit. Batch: `tools/port2/batches/vehicle.txt` (62 functions).',
         'Bar: behavioural identity with the ROM (docs/040 A.2/B.4): the oracle (`rt/w2_oracle.c`, wave-1 oracle + OS-stub',
         'modes) runs the ROM code (mipsi) and the ported C on the same real RDRAM state and requires all 8 MB + the return',
         'value to be byte-identical. Isolation mode: every callee runs as ROM code. Test: `gamecore/wave2/vehicle/test.sh`.', '',
         '**Summary:** ' + ', '.join('%s %d' % (k, v) for k, v in sorted(tally.items(), key=lambda x: -x[1])), '',
         'Verdicts: PASS = every differential identical; VACUOUS = all identical but the ROM changed no byte in any of them',
         'and the function is void (no evidence; never counted as validated); UNTESTED = no context; NOSOURCE = no C body;',
         'KFAIL = listed in known_failures.txt. Contexts: `capture` = real call caught inside a zero-arg ROM parent run;',
         '`capos` = the same with the libultra stub set (test/os_stubs.txt) active; `direct`/`diros` = the function called',
         'on a dump with the arguments of test/direct_spec.txt (void(void) functions: the game\'s own call); `entryos` = an',
         'emulator capture at a REAL function entry (tools/port2/vehicle/emu, /tmp/m64-w2-vehicle/cap: RDRAM + full register',
         'file; missing captures are skipped) run with the libultra stub set. `ref bytes` =',
         'RDRAM bytes the ROM changed summed over all differentials. Kill rate: `tools/port2/vehicle/mutate.py` (mutants',
         'only on lines the oracle inputs execute, clang source coverage); survivors = behaviour the captured states do',
         'not pin, not port defects.', '',
         '| function | addr | size | source used | oracle | diffs | ref bytes | contexts | kill rate (executed lines) | notes |',
         '|---|---|---|---|---|---|---|---|---|---|'] + rows + ['', UPSTREAM]
    open(os.path.join(W2, 'STATUS.md'), 'w').write('\n'.join(L) + '\n')
    print('STATUS.md: ' + ', '.join('%s %d' % kv for kv in sorted(tally.items())))


if __name__ == '__main__':
    main()
