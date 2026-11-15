# 122 — Cleanup lane C1: other-thread waits, the loop V1s, memory / resources

Scope: 14 functions (brief of the cleanup round) plus the four other-thread wait rows that were still in
`tools/port/data/hwonly_proposed.tsv`. Rules: docs/056 (end: every owner decision), docs/118 (`spin=`), docs/119.
Two parts of the work were done by forks of this lane: fork A (the four wave2/loop functions) and fork B
(random_float, car_stats_display); this lane reviewed and merged their files and ran every gate.

## 1. Result

@@RESULT@@

## 2. Changes outside the case files

1. **`gamecore/wave2/ui/support/oracle_w2.c`: poke= / patch= on direct lines.** The batch's first-stage oracle (a
   copy of the wave-1 oracle that `gamecore/wave2/ui/test.sh` requires every `gen/` function to PASS) ignored both
   options on `direct` lines, so func_800CCE5C's designed lines (record chain built with poke=, pak writer
   0x800A2504 patched to a logging stub) faulted there (REF at 0x800CCE70) although the shared evidence oracle passed
   them (docs/116 sec. 5). The fix copies the shared oracle's option parsing (`opt` / `apply_poke` / patch ops, same
   order: poke= first, then patch=) and applies it to the loaded dump before the differential; argument parsing is
   untouched. Behaviour change for existing lines: none of the first-stage lines had patch=; the 42 attract
   designed lines (attract_mode_handler / attract_demo_handler) carry poke=, which this stage used to drop, so they
   now run their designed state here too (as the evidence stage always did). All of them still PASS (wave2/ui PASS,
   37 validated functions).
2. **func_800CCE5C promoted to production**: `unvalidated/` -> `gen/` + `gen/registry.c` (a hand edit of what
   `tools/port2/ui/choose.py` writes, as menu_back in docs/116), its 8 designed lines moved from
   `test/cases_gate_harvest_fF.txt` to `test/cases.txt`, its `tools/coverage/data/unshipped.tsv` row removed,
   mutation re-measured on the new source path.
3. **`pp_spin()` in two more busy-waits** (production fixes: without it the C loop never lets the other thread run,
   so the threaded game would hang there):
   - car_shadow_render (func_800A5D34, `gamecore/wave2/musyx/overrides/func_800A5D34.c`): the poll of
     func_800202C4 (0x800A5F5C..64) until the audio thread has idled every voice (docs/118 sec. 2).
   - func_800C8918 (`gamecore/wave2/loop/gen/` -> `overrides/func_800C8918.c`, `gen/sources.mk` by hand): the pool
     scan 0x800C8A78..0x800C8AA4 restarts while a shutdown-message slot is in use until the audio thread frees it.
4. **The wave2/loop IPA map** (`gamecore/wave2/loop/test/ipa_maps.txt`, `tools/port2/loop/argmaps.txt`) gains
   `800C7110 t0,t1,t2` (draw_ui_element), the row the wave-1 and world maps already have; without it the port's
   call of that ROM routine put its arguments in a0..a2 (validation only: production calls the port).
5. **`tools/port/data/hwonly_proposed.tsv` is empty** (sec. 3).

## 3. The other-thread waits (`spin=`)

Every row of `hwonly_proposed.tsv` was an outcome only another thread triggers. All are now run by the oracle with
`spin=ADDR:SIZE:N[:VAL]` (docs/118: REF gets VAL at the N-th ROM read of ADDR, CAND at the port's N-th
`pp_spin()`), or are unreachable:

| function | rows | now |
|---|---|---|
| func_800E7038 (controller init) | 0x800E7108 f, 0x800E7114 t/f | covered: 8 direct lines in `gamecore/wave2/ui/test/cases_designed.txt` (byte 0x80111950 = 0x80, ended after 1-3 passes, VAL 0 / 0x7F / 1; two lines first leave 128 then 0) |
| func_80014140, func_80011848 | 3 + 3 | already covered by docs/119's `cases_designed_audio16_spin.txt` |
| dma_wait_complete | 0x8008AB34 f, 0x8008AB3C t/f, 0x8008AB48 t/f | covered by `cases_gate_fA_spin.txt` except 0x8008AB3C taken: unreachable (v0 tested non-zero at 0x8008AB28 and never rewritten before it), a `written` row in hwonly.tsv |
| func_800C8918 | 0x800C8A84 f, 0x800C8AA4 t | covered: 4 lines in `gamecore/wave2/loop/test/cases_designed_audio16.txt` (a slot's used byte, spin= on it; one line frees two slots one after the other) |

car_shadow_render: its 56 lines that stopped at the 2nd poll (`stopat=800202C4:2`, which fail once the port calls
`pp_spin()` with no modelled thread: "CAND returned before stopat") now run to completion: all voices idle except voice
0, whose active byte the modelled audio thread clears at its 3rd / 4th read (func_80020274 reads it once before the
first poll), `gamecore/wave2/musyx/cases_designed.txt`. Both outcomes of 0x800A5F54 / 0x800A5F64 run.

## 4. Per function (before -> after)

@@TABLE@@

## 5. Port bugs (fixed in overrides, each with designed lines that FAIL before and PASS after)

- **func_800C813C** (`gamecore/wave2/loop/overrides/func_800C813C.c`, fix 2): the slot insert func_80091FBC received
  0x80152028; the ROM passes the list struct 0x80152020 (0x800C8408 `move a0, s7`, s7 = 0x80152020 from
  0x800C81B0), whose flags (+0 / +1) and head (+8) the insert reads, so the port read the wrong flags and linked the
  slot into 0x80152030. Lines "slot allocated, filled, inserted" of `cases_gate_harvest_c1a.txt`.
- **func_800CC50C** (new `gamecore/wave2/loop/overrides/func_800CC50C.c`): both block frees 0x80095FD8 take the
  block in $a1 and a flag in $a2 (ROM 0x800CC628 / 0x800CC754 `move/lw a1`, `move a2, zero`; map `80095FD8 a1,a2`).
  The draft called it with (0, block, 0): the oracle's ROM callee faulted on address 0x1C, and production ran
  `pp_audio_reverb_update(0, block)`. Now (block, 0). All 15 of its lines FAIL before, PASS after.

## 6. Exclusions (written rows in `tools/port/data/hwonly.tsv`, approved classes)

- dma_wait_complete 0x8008AB3C taken: dominated by 0x8008AB28's test of the same $v0 (unreachable class, 2026-11-15).
- func_800C813C 0x800C83B0 taken: draw_ui_element called with t1 = 1, t2 = 0 always returns 0 (callee-behaviour
  class, 2026-11-14); format_string_parse, the only callee on the paths that read t1 / t2 after it, is a leaf that
  writes neither.
- init_state_continue 0x800FB1B0 taken: the IDO float->int fix-up of r * count / 32768 with count >= 1 (value range).
- game_results_exit 0x80100224 fallthrough: the IDO unsigned->float fix-up of an `lbu` byte (value range).
Proposed by fork A and NOT written (could not be shown): game_results_exit 0x80100028 taken (the dominating flag
test depends on callees reached through indirect calls).

## 7. Reviewed equivalent mutants (`tools/port/data/mutation/equivalent_manual.tsv`, 6 rows)

- engine_sound_update line 401 (s16 -> u16 of the listener argument inside `action > 0`) and line 399 (the condition:
  for a negative action the mutant also calls listener_position_set with a sign-extended negative id, which no
  zero-extended record id can equal, so it writes nothing; the port of 0x800B2D20 compares the same way).
- game_mode_handler lines 21 / 24 / 25 (`fp + 32` -> `fp - 32`) and line 21 (`+ 32` -> `+ 36`): the buffer that
  receives osRecvMesg's message, which the function never reads, moves within / below its own shadow frame (same
  class as func_8010B5D0, docs/117). Its two jam-record mutants (lines 18 / 19) are killed by a new line with
  osJamMesg patched to a logging stub that stores the type halfword of the jammed record (`cases_gate_c1.txt`).

## 8. Left, and why

@@LEFT@@

## 9. Files

- New: this doc; `gamecore/ported/test/cases_gate_c1.txt` (resource lines, func_800A5158, game_mode_handler),
  `gamecore/ported/test/cases_gate_c1b.txt` (fork B: random_float, car_stats_display),
  `gamecore/wave2/loop/test/cases_gate_harvest_c1a.txt` (fork A + init_state_continue byte lines),
  `gamecore/wave2/loop/overrides/func_800CC50C.c`, `gamecore/wave2/loop/overrides/func_800C8918.c` (moved from gen/),
  `gamecore/wave2/ui/gen/func_800CCE5C.c` (moved from unvalidated/).
- Changed: `gamecore/wave2/ui/support/oracle_w2.c`, `gamecore/wave2/ui/gen/registry.c`,
  `gamecore/wave2/ui/test/{cases.txt,cases_designed.txt,cases_gate_harvest_fF.txt}`,
  `gamecore/wave2/musyx/{overrides/func_800A5D34.c,cases_designed.txt}`,
  `gamecore/wave2/loop/{gen/sources.mk,overrides/func_800C813C.c,test/ipa_maps.txt,test/cases_designed_audio16.txt}`,
  `tools/port2/loop/argmaps.txt`, `tools/port/data/{hwonly.tsv,hwonly_proposed.tsv}`,
  `tools/port/data/mutation/{equivalent_manual.tsv,wave1.json,wave2-loop.json,wave2-ui.json,wave2-musyx.json}`,
  `tools/coverage/data/*` (regenerated).
