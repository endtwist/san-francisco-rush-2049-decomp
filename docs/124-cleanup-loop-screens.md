# 124 — Cleanup lane C3: the five wave-2 loop screen handlers

Cleanup round, lane C3. Scope: five wave-2 / loop screen handlers that were V1 after the final pass (docs/116 sec. 6):
func_800D7634 (audio options step), func_800DB1E0 (options menu step), func_800F1930 (ghost / save screen step),
func_800F207C (high-score name entry, one player), func_800F45F8 (circuit session pack and level-up). docs/116 had
put their open outcomes down to menu / Controller Pak / ghost states that no capture holds and to blocking message
queues. Rules: docs/080 (levels), docs/056 sec. 9 and the owner decisions after it.

## 1. Result

**All 5 reach V3.** No exclusion outside the approved classes; 12 HWONLY rows of the class "unreachable branches
ruled out by the ROM's own code" (owner decision 2026-11-15), each with its proof; one reviewed equivalent mutant.
**One port with five ROM disagreements** (func_800D7634) is fixed in an override; designed lines failed before the
fix and pass after it (sec. 3).

| function | addr | before: level, branches, kill | after: level, branches, kill |
|---|---|---|---|
| func_800D7634 | 0x800D7634 | V1, 16 % of 41, 3/6 | **V3**, 81/81 = 100 % (1 HWONLY), 6/6 |
| func_800DB1E0 | 0x800DB1E0 | V1, 58 % of 26, 3/8 | **V3**, 52/52 = 100 %, 5/5 (1 reviewed equivalent; 5/6 without it) |
| func_800F1930 | 0x800F1930 | V1, 65 % of 46, 8/8 | **V3**, 82/82 = 100 % (10 HWONLY), 8/8 |
| func_800F207C | 0x800F207C | V1, 41 % of 46, 3/8 | **V3**, 92/92 = 100 %, 8/8 |
| func_800F45F8 | 0x800F45F8 | V1, 18 % of 33, 6/8 | **V3**, 65/65 = 100 % (1 HWONLY), 6/6 |

Branches: covered ROM outcomes / (2 x branches - HWONLY outcomes), evidence oracle (shared driver) over every case
line of the function. Kill: `tools/port/mutgate_w2.py loop --per 8`, archived in
`tools/port/data/mutation/wave2-loop.json` (killed / (mutants - equivalents), identical-object equivalents excluded by
the tool). Differentials (all PASS, 0 FAIL): func_800D7634 306, func_800DB1E0 154, func_800F1930 315,
func_800F207C 224, func_800F45F8 199.

Done count (`reachmap.py report`, this branch): **1632 -> 1637 of 1664** (sec. 6).

## 2. Routes, per open branch

All open outcomes were reachable from real captured states with designed edits (route 1); none needed a new capture
(route 2), and no blocking message queue had to be modelled with `inject=` (route 3): the queues these functions
receive from already hold a message in the dumps used (0x80142728: validCount 1), or the receiving callee is not
under test and is replaced on both sides by a logging `stub=`. What decided each function:

- **func_800F45F8** (session pack; 28 open outcomes, nearly all in the `mode == 3` arm). Base: the battle / race
  dumps where the function already runs (battle_k1 / battle_k2 / race_t1; the session block is at 0x8013A71C there,
  reached through 0x8014A160 -> +0 -> +44 -> +0 -> +1780). Edits: session mode = 3, level 0..6, the six ranking
  records 0x80154450 + 76 i (place at +1, score at +2) with the first / second place rotated through all six
  entries, one or two players (0x8014A108), score differences 3 / 10 / 25. `net_session_update` (0x800F34D8) recomputes
  the rankings from the session bits before the arm reads them, so it is replaced by a logging `stub=800F34D8` on
  both sides (it is not under test; its own port is validated elsewhere). One outcome is unreachable (sec. 4).
- **func_800F207C** (name entry; 46 open outcomes). Base battle_k1 (player in s0, the IPA map). Edits: the
  player's input record 0x8014A118 + 76 p (repeat word +12, pressed word +4), cursor 0x80144010 + 2 p over every
  special value (-1 / -2 / -3) and the row / column boundaries (0, 2, 3, 5, 6, 8, 9, 17, 18, 44..53), name length
  0x80144C40 + 2 p (0, 3, 4, 5, 11, 12), name bytes 0x80143A50 + 13 p (with and without trailing spaces), the
  15-byte row / place owner table 0x80151AC0, and `viDeadlinePassed` made true by its two timer words
  (0x8002EB9C <= 0x8002EB64). Players 1 / 2 with the neighbouring length words zeroed and a set low bit in the word
  before the input record kill the index / address mutants.
- **func_800F1930** (ghost / save screen; 23 open outcomes). Base battle_k1. Edits: selection 0x80144DA0 (0..3),
  index 0x801460C0, the four-entry table 0x801461C0, the flags 0x801460FC / 0x80146131 / 0x801460F0 / 0x80146148,
  held 0x80156944 and pressed 0x8015694C pad words. Every A / B line reaches func_800CC040 (the ghost / pak save
  routine: it receives on the pak message queue and writes through the slot pointer 0x801461A8, which is 0 here, so
  its ROM code faults); it is replaced on both sides by `stub=800CC040/4:1` and `/4:0` (both return outcomes), which
  also logs and compares its four arguments. 10 outcomes are unreachable (sec. 4).
- **func_800DB1E0** (options menu; 14 open outcomes). Bases: the real options-menu dump
  `dumps/ported/boot/menu_options_f01700.bin.gz` (mode 0x200: the attract-class pad words) and battle_k1 (mode
  0x400000: the per-player pad words). Edits: held / pressed words, cursor 0x80116D9C over all 14 rows plus 14 / 15
  (the jump-table guard, covered, not excluded), the row-enable table 0x80116D14 with gaps, window rows 0x80149B84 /
  scroll 0x80149DA2 for every clamp, the level 0x8013FEC8 wrap, both exit flags in both mode classes, the time
  display entry 0x80156CF0 / flag 0x80116DA8. Row 0's resource reload (func_800A510C) waits on the gfx-task count
  0x8002EB70, which another thread clears; those lines set it to 0 (`h:8002EB70:0`) and run with the libultra stub
  set (`diros`), so the wait is not entered (the wait is in the callee, not in this function).
- **func_800D7634** (audio options; 38 open outcomes). Same two bases and pad words. Edits: pending flag 0x8011062C,
  row 0x80110638 (0..4), track 0x80110640 (0, 1, 3, 5, 11, 12, 13), the music / sfx volume bytes 0x80146115 /
  0x80146114 (0, 5, 10), the toggle 0x80146117, both exit flags, the credits toggle entry / flag. The receive on
  0x80142728 does not block: the dumps hold one message in that queue. Writing these lines found the port bugs of
  sec. 3. One outcome is unreachable (sec. 4).

Case file: `gamecore/wave2/loop/test/cases_gate_harvest_cC3.txt` (923 lines; picked up by
`tools/port/w2_evidence.sh` like the other gating harvest files). Lines were generated by small scripts over the grids
above, run through the evidence oracle with `-S`, and kept only when every differential was a clean PASS (5 of 272
func_800D7634 candidates and 2 of 124 func_800DB1E0 candidates were dropped: the ROM faulted in a callee, at
0x800B44B8 (null pointer, exit path with the mode class swapped on the options dump) or 0x800B36BC); func_800F1930's 1557 clean candidates were reduced to 255 with distinct
behaviour (write signature + branch set).

## 3. Port bug fixed: func_800D7634 (override)

`gamecore/wave2/loop/overrides/func_800D7634.c` (registered in `gen/sources.mk` / `gen/registry.c` like the other
overrides). The generated port (from a draft of the credits group) disagreed with the ROM in five places, none
reached by any captured state (no capture holds the audio options screen with a pad input):

1. **speed_set argument order.** 0x800C9210 takes (f20, f22, s1, s2) (IPA map); the draft passed (s1, s2, level, rate)
   as `"iiff"`, so the volume level / rate floats and the two flags went to the wrong registers. Every left / right /
   select line that sets a volume FAILed (the queued audio message at 0x80142DF4.. differed: REF 0.5 / 0.05, port 1 /
   garbage). Now `"ffii"` like every other port that calls it.
2. **Row 0 volume byte.** The left / right arm of row 0 adjusts 0x80146108 + 13 (0x800D79D8 `lb t6, 13(v1)`), not
   + 0.
3. **Row 3 toggle byte.** Row 3 toggles 0x80146108 + 15 = 0x80146117 (0x800D7BEC `lb v0, 15(v1)`); the draft
   computed 0x8014000D + 24840 + 15 = 0x80146124 (diff of 2 bytes at 0x80146117 / 0x80146124).
4. **func_800D6160 parameter.** The music-start routine takes its one parameter in t0 (IPA map); the ROM sets t0 = 0
   (delay slots 0x800D783C / 7964 / 7BDC); the draft passed (6, 0), so t0 = 6 and the callee took its `mode != 0`
   arm (rate 1.0 instead of 0x801241A8): 4 bytes differed on every line that reaches track 12 with mode class 0.
5. (no observable effect) the attract-class pad branch sets a1 = 0x80156958 (0x800D7690/94), not 0x8015695C; a1 only
   reaches 0x800D71D0, which overwrites it unread. The calls of 0x800D71D0 and 0x800D6E00 now use their registry
   signatures ("" and "i"); both callees overwrite the extra argument registers before reading them
   (0x800D6E7C sets a0 / a1 at 0x800D6E8C; 0x800D6E00 sets a1 at 0x800D6E14).

The regcheck allow-list (`tools/port/data/regcheck_allow.txt`) had tolerated exactly these four call-signature
disagreements of func_800D7634 (0x800C9210, 0x800D6160, 0x800D71D0, 0x800D6E00); all four lines are deleted
(`make -C gamecore/ported regcheck`: 0 errors, 69 allow-listed).

Before / after: the designed lines over the generated port: 103 of 259 differentials PASS, the rest FAIL by 2-12 bytes
(fixes 1-3); after fixes 1-3, 12 FAIL by 4 bytes at 0x80142E10 (fix 4); after fix 4 every line PASSes (306 / 306
with the older lines).

No other function in scope had a port bug: every designed line of func_800DB1E0, func_800F1930, func_800F207C and
func_800F45F8 agreed with the ROM on its first run.

## 4. HWONLY rows (method `written`, class: unreachable branches ruled out by the ROM's own code)

12 rows in `tools/port/data/hwonly.tsv`, each with its proof:

| function | outcome(s) | why it never runs |
|---|---|---|
| func_800D7634 | 0x800D78B8 taken | `beql v0, zero` closing an IDO `do { } while (0)`: v0 = 1 on every path into it (0x800D78A8 delay slot of the taken bgezl, 0x800D78B4 on the other two paths) |
| func_800F45F8 | 0x800F4684 taken | `blez a1`, a1 = 6 - v1 with v1 the constant 0 or 2 set just above (0x800F464C / 0x800F4650): a1 is 6 or 4 |
| func_800F1930 | 0x800F19A0 fallthrough | entry skip loop: the body runs with sel 1 or 2 only, so t9 = sel - 1 is 0 or 1 and `bgez t9` always branches |
| func_800F1930 | 0x800F19B8 fallthrough | after the body v1 is 0 or 1; 1 loops back at 0x800F19B0, so `bne v1, 2` always branches |
| func_800F1930 | 0x800F19D0 both, 0x800F19D8 both | only reached from the fall-through of 0x800F19B8 (row above) |
| func_800F1930 | 0x800F1B30 taken | t6 = pad & 0x800 tested after the same register gave pad & 0xC00 != 0 and pad & 0x400 == 0 |
| func_800F1930 | 0x800F1C80 taken | with sel == 2 after the entry loop, table[idx] was 0 or 1 when the loop exited (0x800F1974 / 0x800F197C) and nothing stores idx or the table or calls out before the reload; 0x800F1C54 found it != 0, so it is 1 |
| func_800F1930 | 0x800F1C9C both | only reached from the taken outcome of 0x800F1C80 (row above) |

Not excluded: the jump-table guard of func_800DB1E0 (cursor row >= 14, 0x800DB448) is covered by designed lines
with cursor 14 / 15 (the ROM runs them cleanly; the port agrees). Nothing in scope is an other-thread outcome: the only
busy-wait reached (0x8002EB70 in func_800A510C) is in a callee and not counted for these functions.

## 5. Reviewed equivalent mutant

`tools/port/data/mutation/equivalent_manual.tsv`, one row: func_800DB1E0 `'pp_ld_s16(' -> 'pp_ld_u16(' line 61`, the
cursor read of the scroll clamp. For a negative cursor the u16 read gives want + 65536, the same value mod 2^16; every
store of `want` is a halfword, so it stores the same bits; a store happens iff v != want, and in the two cases where
only one side stores (v equal to the s16 or to the u16 value) the other side's store writes the halfword already
there. 0x80149DA2 and v are identical afterwards and `want` is not used again. (The function is at 5/6 = 83 % without
this row.)

## 6. Gates and counts

Base: main 62d4558 (main did not move during the lane). All with `GC_BUILD_DIR=/tmp/cC3-build` unless noted.

| gate | result |
|---|---|
| `gamecore/run_all.sh` (every suite) | **21 PASS, 0 FAIL, 2 SKIP** (ai: no test.sh; track: legacy /tmp/m64ctl absent); wave2/loop evidence 59 PASS VALIDATED, 0 FAIL, differentials 4336/4365 (the 29 are entity_spawn_init's known failure) |
| `make -C gamecore/ported regcheck` | 0 errors (69 allow-listed, 4 fewer than before) |
| `tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources` (`GC_BUILD_DIR=/tmp/cC3-pt`) | **6/6 PASS**, 0 stubs |
| `tools/playable/run --resources /tmp/verify13/pt/resources --modes` | **PASS** (menu_audio / menu_options modes included) |
| `tools/gate/no_rom.sh --strict` (`GC_BUILD_DIR=/tmp/cC3-nr`; production changed: the func_800D7634 override) | **PASS** (0 ROM-image reads, 0 misses, 0 code-guard stops) |

Mutation: `mutgate_w2.py loop --per 8 --names <the five>` (re-run for func_800F207C and func_800D7634 after the
kill-directed lines / the final override edit), archived by the tool into `tools/port/data/mutation/wave2-loop.json`;
the build-dir `mutation_gate.json` was moved aside before the snapshot so `report.py` reads the archive.

Snapshot: `reachmap.py evidence --build-dir /tmp/cC3-build --parts wave2/loop`, `lane_evidence.py`, `report`:
live 1664, **done 1632 -> 1637** (V3 1366 [100 HWONLY excluded], EMPTY 7, NOMUT 133, NOOUT 7, REPLACED 124);
`levels.tsv` changes exactly the five scope rows (V1 -> V3), nothing else moved.

Tool notes (no tool changed): `hwonly.py scan --gcb /tmp/cC3-build` was run, but in this environment (no fe10 /
boot-overlay coverage input) it only DROPPED 86 existing rows of overlay / boot functions (0x8000BF00, 0x8038xxxx-
0x803Axxxx) and added nothing; its output was discarded and the file is main's plus this lane's 12 written rows.
`replaced.py` was run and only reworded the "via" text of 24 REPLACED rows (same classes, same count); that
output was discarded too.

## 7. Left open

Nothing in scope. Not touched, noticed on the way: the stale allow-list lines were the only regcheck items of
func_800D7634; the regcheck NOTE on 0x8038A408 (wave2/vehicle entity_physics_update, non-production) is unrelated.

## 8. Files

- `gamecore/wave2/loop/overrides/func_800D7634.c` (new), `gamecore/wave2/loop/gen/sources.mk`, `gen/registry.c`
- `gamecore/wave2/loop/test/cases_gate_harvest_cC3.txt` (new)
- `tools/port/data/hwonly.tsv` (+12 written rows), `tools/port/data/mutation/equivalent_manual.tsv` (+1),
  `tools/port/data/mutation/wave2-loop.json` (5 entries re-archived), `tools/port/data/regcheck_allow.txt` (-4)
- `tools/coverage/data/{dispatch,evidence,levels,...}` regenerated (sec. 6)
