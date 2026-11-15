# 115 — Boot timing and the controller bit-pattern wait (func_800E7038 / func_800E7134)

Follow-up of docs/070 "Batch 16 ... known deviation". The ROM-faithful BYTE compare on 0x80111950 is back in
`gamecore/wave2/ui/{gen,overrides}/func_800E7038.c` and `func_800E7134.c` (KNOWN DEVIATION comments removed);
the busy-wait uses `pp_spin()` (boot_os_spin). The model and the runner were fixed instead of the port.

## 1. What the emulator does (evidence)

`m64sbs` (tools/sbs/emu, `SBS_CALLS=...`, race1p session, cov10/sbs core) logs every call with its VI and COUNT:

| event | emulator VI | COUNT |
|---|---|---|
| osInitialize 0x80007E80 (game entry) | 0 | 6 405 067 |
| code-image inflate_rom 0x80006814 (main thread) | 0 .. 21 | 6.42 M .. 24.20 M |
| sim thread pad_init 0x800E7710 -> osContInit 0x80009450 | 22 | 24.31 M (>= 0x0165A0BC = 500 ms: no timer wait) |
| game_late_init 0x800EEA7C | 22 | 24.31 M |
| __osContGetInitData (bit pattern written) | 22 | 24.32 M |
| first pad read 0x800E73D8 | 23 | |
| game thread's func_800E7038 (via 0x800EE820) | 24 | 26.61 M (byte already != 0x80: no spin) |
| first game_loop 0x800FD464 | 24 | 26.60 M |

VI fields are 811 092 counts in the emulator. So on the N64 the wait in func_800E7038 is real code that just
does not spin: COUNT is far from 0 at the game's entry (PIF + IPL3 time) and the main thread is busy
decompressing the code image for ~22 fields, so when osContInit runs its 500 ms power-on deadline is past.

## 2. Why the playthroughs lost their input (cause)

The runner's CPU is infinitely fast and its COUNT started at 0 at field 0. The sim thread therefore ran
osContInit at field 0, saw osGetTime < 500 ms and slept on a timer until field 30; the main thread hit the
faithful spin in game_late_init at field 0 and waited there; the game thread started at field ~30.
Before the game thread runs, the game state word 0x801174B4 still holds its static value **0xFFFFFFFF**.
The runner stepped session scripts from field 1 on, so the first `waitstate 40000000` of
`_to_mainmenu_nopak.inc` matched at **field 2** (0xFFFFFFFF & 0x40000000), the two START presses were made
at fields ~32 / ~62 during boot, the script then waited 900 fields for the main menu (TIMEOUT) and every
later step was out of phase (attract demo, then 0x8010DCFC). The "START at 300 / 360 not seen" of docs/070
was a misreading: those are the absolute-field `--modes` / key scripts, which kept working.
The emulator frontends (m64cov / m64sbs) step the script in mupen's frame callback, i.e. from the first
completed gfx task on; at that point the state is already 1. The scripts are correct; the runner's session
clock and the boot timing were not.

(Under the old WORD compare the game thread simply started at field ~1, 23 fields earlier than the
emulator, before any controller init. That is also why docs/084 sec. 3a / docs/111 sec. 8 found the first
state-2 pass blind to START held from power-on.)

## 3. Fix

1. `gamecore/boot/boot.h` `BOOT_COUNT0` / `boot_os.c`: COUNT at power-on = the emulator's COUNT at
   osInitialize in host field units: 6 405 067 * 781 250 / 811 092 = 6 169 409. Field k starts at
   COUNT = BOOT_COUNT0 + k * 781 250 (vi_retrace, hw_step / boot_os_spin_in_field next-VI, AI end); timer
   and AI durations are relative and unchanged. osContInit's deadline now ends at field 22.1 (emulator: its
   init at VI 22). The code-image inflate's CPU time itself is still not modelled (the host waits on the
   timer where the emulator computes); the endpoints agree within 1-2 fields.
2. `tools/playable/run.c`: session scripts start at the first gfx task (the emulator frontends' first frame
   callback); `--dump-first STATE` likewise ignores the pre-game 0xFFFFFFFF (playable_keys dumped at field 1).
3. `tools/sbs/sbs_runner.h`: the AI end mapping uses BOOT_COUNT0; and a new ordering rule (SBS_SYNC_AI,
   default on): at a game-thread sync point, every AI buffer start the emulator made before that point must
   have been made on the host (in-field events are let pass, as for the pad-read stream). Needed because the
   emulator's game thread enters its first game_loop late in VI 24 (after two AI interrupts), the host's at
   the field start; main's run matched at frame 0 only because its sim thread had not read the pads yet
   (osContInit at field 30), which made the pad stream "behind" and let the same in-field events pass.

Timeline now (battle2p): state 1 at field 23, 0x40000000 at field 206 = 180 fields after state 2 (emulator:
VI 47 -> VI 227, also 180; main: 206 fields).

## 4. Gates (before = main f8c5f18 with the word compare, after = this branch with the byte compare)

| gate | before | after |
|---|---|---|
| playthru_gate (/tmp/verify13/pt/resources) | battle2p, ghost, race_end, stunt PASS; circuit FAIL 0x8039C140, totals FAIL 0x80394058 | same (circuit / totals: the same unported drafts) |
| byte compare on main's model (docs/070) | 6 of 6 FAIL (0x8010DCFC) | - |
| `run --modes` | PASS | PASS; `pakmgr` now reaches 0x04000000 (CONTROLLER PAK manager, as the emulator's bootstart) and stops on the unported 0x803990D0 at field 26 (row only, verdict PASS) |
| app_selftest | PASS (main) | ALL PASS |
| playable_keys | PASS (main) | PASS (3 runs, 0 mismatches) |
| sbs gate (race1p) | first_divergence 473 | first_divergence 473 (without the AI ordering rule: 0, MusyX AI queue 0x800381F8) |
| pak.sh | PASS | PASS |

Logs: /tmp/bt-base (main), /tmp/bt-fix, /tmp/bt-fixa, /tmp/bt-fixs (this branch).
Still open: the code-image inflate's CPU time (main thread busy fields 0..22 in the emulator), and the
docs/111 sec. 8 pak manager now being reached in the runner (0x803990D0 unported).
