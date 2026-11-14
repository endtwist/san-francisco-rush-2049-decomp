# 107 — batch 15, lane A (audio): the remaining live audio functions

Scope: every live, not-done function of subsystem `audio` (`tools/plan/inventory/functions.csv`; class from
`tools/coverage/data/levels.tsv`; live = not in `dead.tsv`) at the batch 14 snapshot: **162**, of which the 2 LANE
rows (audio_thread_entry, lzss_decode) and the E2E row (race_load_slot_release) belong to another lane. The 159 worked
here were 61 V1, 52 UNTESTED, 27 V2, 19 VACUOUS. Method as docs/086 / docs/098: real dumps or entry captures plus a
small commented perturbation (`patch=` / `regs=` / `poke=` / `stub=`) applied to BOTH the ROM reference and the port;
the ROM code runs in mipsi and is the truth; each case line names the branch outcome or mutant it targets. Levels and
classes are docs/080 (V1 / V2 / V3) and docs/056 sec. 9 (HWONLY, NOMUT, NOOUT).

## 1. Result

| | before (batch 14) | after |
|---|---|---|
| scope (159) done | 0 | **126** = V3 111 (22 of them with HWONLY outcomes excluded) + NOMUT 11 + NOOUT 4 |
| scope not done | 159 | 33 = V2 18, V1 13, VACUOUS 1, UNTESTED 1 |
| live inventory done (`reachmap.py report`) | 1059 | **1185** (V3 848 -> 959 [36 HWONLY excluded], NOMUT 112 -> 123, NOOUT 2 -> 6) |
| musyx evidence oracle | 311 VALIDATED / 35 VACUOUS / 13 UNTESTED, 40,109 differentials | **375** VALIDATED / 22 VACUOUS / 5 UNTESTED, **41,096** differentials, all identical |

Moves: UNTESTED -> V3 35, -> NOMUT 9, -> V2 3, -> V1 3, -> VACUOUS 1; VACUOUS -> V3 13, -> NOOUT 4, -> NOMUT 1,
-> V2 1; V1 -> V3 48, -> NOMUT 1, -> V2 2; V2 -> V3 15. No function outside the scope changed class (checked
against the batch 14 `levels.tsv`).

**Port bugs: none in the scope.** Every one of the 1,054 new case lines agrees ROM vs C (musyx 0 FAIL, ported 0 FAIL;
the few INVALID lines are deliberate: the ROM's own `break 7` divide trap on a data-dependent divisor, kept so the
branch outcome counts, as the baseline already did). One bug found outside the scope, in an unshipped draft:
`gamecore/wave2/musyx/gen/lzss_decode.c` calls `inflate_io_wait` 0x80004A10 as `void` and keeps reading the old
buffer, but the ROM routine returns the next input buffer in **t1** (`move $t1, $s1` at 0x80004AD4, its jr at
0x80004AF4) and lzss_decode 0x80004AFC reads its input through t1. That draft is not in the production dispatch
table (lzss_decode is a LANE row, implemented natively by the boot spine, docs/072), so nothing that runs is wrong;
it is reported, not changed (other lane's function; a fix also needs an IPA return-register map, sec. 6).

## 2. Files

| file | what |
|---|---|
| `gamecore/wave2/musyx/test/cases_designed_audio15_u1.txt` (164 lines), `_u2.txt` (191) | the 52 UNTESTED musyx functions: designed `direct` states on two dumps each (race_t1 + stunt1_t02 / battle_start), `__osContRamWrite` on its entry captures |
| `gamecore/wave2/musyx/test/cases_designed_audio15_v1a.txt` (201), `_v1b.txt` (397) | the V1 / VACUOUS musyx functions; v1a also uses the new boot-path entry captures (below) |
| `gamecore/wave2/musyx/test/cases_designed_audio15_v2.txt` (37) | kill-directed lines for the V2 musyx functions |
| `gamecore/ported/test/cases_gate_audio15.txt` (64) | the 14 wave-1 audio functions (globbed by gather_cases.py); the rumble thread in `loop` mode |
| `gamecore/wave2/musyx/test.sh` | passes `test/cases_designed_audio15_*.txt` to `tools/port/w2_evidence.sh` |
| `tools/audio/b15/audio15_boot.txt`, `tools/audio/b15/emucap.py` | emulator session (power-on, title, attract) and capture driver that produced the boot-path entry captures `dumps/b15a/emu/v1a_boot/cap/` (43 files, gitignored; copied to the main checkout's `dumps/b15a/`) |
| `tools/port/data/hwonly.tsv` | +92 `written` rows in approved classes (sec. 4) |
| `tools/port/data/noout.tsv` | +4 rows (sec. 4) |
| `tools/port/data/hwonly_proposed.tsv` | 46 proposed exclusions that are NOT an approved class: owner call (sec. 5); read by no tool |
| `tools/port/data/mutation/wave2-musyx.json`, `wave1.json` | mutation archive of every function run (`mutgate_w2.py musyx --per 8`, `mutgate.py --per 8`) |
| `tools/coverage/reachmap.py` | `evidence --parts P1,P2`: replace only the rows of the report.py parts a build dir ran (sec. 7) |
| `tools/coverage/data/*` | regenerated (`reachmap.py evidence --build-dir /tmp/b15A-final --parts wave1,wave2/musyx`, `reachmap.py report`) |

How the evidence enters the count: the lane's lines are ordinary oracle case lines, so the musyx and ported oracles
judge them and `tools/port/report.py` rows carry the levels (no lane-table claim is needed, unlike docs/105's hand
ports). `reachmap.py evidence --parts wave1,wave2/musyx` folds the lane build's rows for those two parts into the
committed snapshot `data/evidence.tsv` without touching the other parts' rows (`evidence.meta.json` records the
build per part); `reachmap.py report` then regenerates `levels.tsv`, `gaps.tsv`, `reachmap.md`. No address of the
scope is shadowed by a hand adapter in `data/dispatch.tsv` (only the out-of-scope E2E row 0x80096130 is).

## 3. Per function (before -> after)

Before = batch 14 snapshot (`levels.tsv` class, `evidence.tsv` branch % and kill). After = `levels.tsv` regenerated
from the final build `/tmp/b15A-final` (`dumps/b15a/base.sh` with `TAG=final`: full musyx + ported test runs,
`report.py`). Branch outcomes are % of 2 x branches after HWONLY exclusion; "kill" is killed / counted mutants of the
`--per 8` sample.

| function | addr | before | br % / kill before | after | branch outcomes after | contexts | kill after |
|---|---|---|---|---|---|---|---|
| inflate_io_wait | 0x80004A10 | UNTESTED | – / – | UNTESTED | – | – | – |
| __osContRamWrite | 0x8000F680 | UNTESTED | – / – | V1 | 73 % of 15 | 6 | 6/6 |
| func_800108E0 | 0x800108E0 | UNTESTED | – / – | V1 | 75 % of 2 | 2 | 3/5 |
| func_800109C0 | 0x800109C0 | UNTESTED | – / – | V3 | 100 % of 1 | 2 | 1/1 |
| func_80010D3C | 0x80010D3C | UNTESTED | – / – | NOMUT | 100 % of 0 | 2 | – |
| func_80014140 | 0x80014140 | UNTESTED | – / – | V1 | 25 % of 2 | 2 | 2/2 |
| func_80014434 | 0x80014434 | UNTESTED | – / – | NOMUT | 100 % of 0 | 2 | – |
| func_800144F0 | 0x800144F0 | UNTESTED | – / – | V3 | 100 % of 1 | 2 | 1/1 |
| func_80014C18 | 0x80014C18 | UNTESTED | – / – | V3 | 100 % of 0 | 2 | 4/4 |
| func_80014C40 | 0x80014C40 | UNTESTED | – / – | VACUOUS | 100 % of 0 | 2 | – |
| func_80014C60 | 0x80014C60 | UNTESTED | – / – | V3 | 100 % of 0 | 2 | 7/7 |
| func_80014D30 | 0x80014D30 | UNTESTED | – / – | V3 (3 HWONLY excl.) | 100 % of 4 | 2 | 2/2 |
| func_80014EBC | 0x80014EBC | UNTESTED | – / – | V3 | 100 % of 0 | 2 | 5/5 |
| func_80014EE8 | 0x80014EE8 | UNTESTED | – / – | V3 | 100 % of 0 | 2 | 5/5 |
| func_80015720 | 0x80015720 | UNTESTED | – / – | V3 | 95 % of 10 | 2 | 8/8 |
| func_800158D8 | 0x800158D8 | UNTESTED | – / – | V3 | 100 % of 8 | 2 | 8/8 |
| func_80015A0C | 0x80015A0C | UNTESTED | – / – | V3 | 95 % of 10 | 2 | 8/8 |
| func_80015C0C | 0x80015C0C | UNTESTED | – / – | V3 | 100 % of 8 | 2 | 8/8 |
| func_800161A0 | 0x800161A0 | UNTESTED | – / – | V3 | 100 % of 7 | 2 | 8/8 |
| func_80016EE0 | 0x80016EE0 | UNTESTED | – / – | V3 | 100 % of 1 | 2 | 2/2 |
| func_80016F58 | 0x80016F58 | UNTESTED | – / – | V3 | 100 % of 0 | 2 | 5/5 |
| func_800177EC | 0x800177EC | UNTESTED | – / – | V2 | 100 % of 0 | 2 | 0/1 |
| func_80017824 | 0x80017824 | UNTESTED | – / – | V2 | 100 % of 0 | 2 | 0/1 |
| func_80018FA4 | 0x80018FA4 | UNTESTED | – / – | NOMUT | 100 % of 1 | 2 | – |
| func_8001906C | 0x8001906C | UNTESTED | – / – | NOMUT | 100 % of 1 | 2 | – |
| func_80019144 | 0x80019144 | UNTESTED | – / – | NOMUT | 100 % of 1 | 2 | – |
| func_80019370 | 0x80019370 | UNTESTED | – / – | NOMUT | 100 % of 1 | 2 | – |
| func_80019490 | 0x80019490 | UNTESTED | – / – | V3 | 88 % of 24 | 2 | 4/5 |
| func_80019AA8 | 0x80019AA8 | UNTESTED | – / – | V3 | 100 % of 1 | 2 | 8/8 |
| func_80019BE4 | 0x80019BE4 | UNTESTED | – / – | V3 | 100 % of 4 | 2 | 6/7 |
| func_80019C8C | 0x80019C8C | UNTESTED | – / – | V3 | 91 % of 11 | 2 | 7/8 |
| func_80019F48 | 0x80019F48 | UNTESTED | – / – | V3 | 100 % of 18 | 2 | 5/5 |
| func_8001B744 | 0x8001B744 | UNTESTED | – / – | NOMUT | 100 % of 0 | 2 | – |
| func_8001CC9C | 0x8001CC9C | UNTESTED | – / – | NOMUT | 100 % of 1 | 2 | – |
| func_8001CCC0 | 0x8001CCC0 | UNTESTED | – / – | V2 | 100 % of 1 | 2 | 0/1 |
| func_8001CCDC | 0x8001CCDC | UNTESTED | – / – | V3 (15 HWONLY excl.) | 100 % of 16 | 2 | 8/8 |
| func_8001D084 | 0x8001D084 | UNTESTED | – / – | V3 | 100 % of 3 | 2 | 4/5 |
| func_8001D4CC | 0x8001D4CC | UNTESTED | – / – | NOMUT | 100 % of 1 | 2 | – |
| func_8001D944 | 0x8001D944 | UNTESTED | – / – | V3 | 100 % of 8 | 2 | 6/7 |
| func_8001DA74 | 0x8001DA74 | UNTESTED | – / – | V3 | 100 % of 10 | 2 | 4/5 |
| func_8001E940 | 0x8001E940 | UNTESTED | – / – | V3 | 100 % of 1 | 2 | 1/1 |
| func_800206AC | 0x800206AC | UNTESTED | – / – | V3 | 100 % of 5 | 2 | 8/8 |
| func_80020DA8 | 0x80020DA8 | UNTESTED | – / – | V3 | 100 % of 5 | 2 | 7/7 |
| func_800215A8 | 0x800215A8 | UNTESTED | – / – | V3 | 100 % of 3 | 2 | 6/6 |
| func_8002165C | 0x8002165C | UNTESTED | – / – | V3 | 100 % of 5 | 2 | 5/6 |
| func_80021700 | 0x80021700 | UNTESTED | – / – | V3 | 100 % of 2 | 2 | 8/8 |
| func_80023754 | 0x80023754 | UNTESTED | – / – | V3 | 100 % of 3 | 2 | 4/4 |
| func_80023AD4 | 0x80023AD4 | UNTESTED | – / – | V3 | 100 % of 2 | 2 | 6/7 |
| func_80023B50 | 0x80023B50 | UNTESTED | – / – | V3 | 100 % of 2 | 2 | 8/8 |
| func_80024BF0 | 0x80024BF0 | UNTESTED | – / – | V3 | 100 % of 0 | 2 | 5/5 |
| func_80024C9C | 0x80024C9C | UNTESTED | – / – | V3 | 100 % of 0 | 2 | 6/6 |
| audio_channel_priority | 0x80094A54 | UNTESTED | – / – | V3 | 80 % of 10 | 2 | 7/8 |
| func_80011074 | 0x80011074 | VACUOUS | 50 / – | V3 | 100 % of 1 | 64 | 1/1 |
| func_800110C4 | 0x800110C4 | VACUOUS | 50 / – | V3 | 100 % of 1 | 64 | 1/1 |
| func_800118C0 | 0x800118C0 | VACUOUS | 100 / – | V3 | 100 % of 1 | 19 | 1/1 |
| func_80011CD8 | 0x80011CD8 | VACUOUS | 100 / – | V3 | 100 % of 1 | 64 | 1/1 |
| func_800146AC | 0x800146AC | VACUOUS | 100 / – | NOOUT | 100 % of 0 | 64 | – |
| func_80014CFC | 0x80014CFC | VACUOUS | 100 / – | NOOUT | 100 % of 0 | 8 | – |
| func_80014D08 | 0x80014D08 | VACUOUS | 100 / – | NOOUT | 100 % of 0 | 22 | – |
| func_80016F80 | 0x80016F80 | VACUOUS | 50 / – | V3 | 100 % of 1 | 22 | 4/4 |
| func_80018C2C | 0x80018C2C | VACUOUS | 8 / – | V3 | 83 % of 6 | 22 | 5/6 |
| func_80018FEC | 0x80018FEC | VACUOUS | 75 / – | V3 | 100 % of 2 | 21 | 8/8 |
| func_80019194 | 0x80019194 | VACUOUS | 6 / – | V2 | 100 % of 8 | 22 | 6/8 |
| func_8001D578 | 0x8001D578 | VACUOUS | 25 / – | V3 | 100 % of 2 | 64 | 2/2 |
| func_800202C4 | 0x800202C4 | VACUOUS | 62 / – | V3 | 88 % of 4 | 64 | 4/4 |
| func_80021548 | 0x80021548 | VACUOUS | 50 / – | NOMUT | 100 % of 1 | 22 | – |
| func_80021F68 | 0x80021F68 | VACUOUS | 100 / – | V3 | 100 % of 0 | 5 | 4/4 |
| func_80022324 | 0x80022324 | VACUOUS | 67 / – | V3 | 100 % of 3 | 4 | 6/6 |
| func_800949D4 | 0x800949D4 | VACUOUS | 17 / – | V3 | 100 % of 6 | 4 | 5/5 |
| func_80096288 | 0x80096288 | VACUOUS | 100 / – | NOOUT | 100 % of 1 | 41 | – |
| audio_priority_find | 0x800BA46C | VACUOUS | 39 / – | V3 | 94 % of 9 | 18 | 4/4 |
| func_80010840 | 0x80010840 | V1 | 50 / 3/5 | V1 | 75 % of 2 | 2 | 3/5 |
| func_80010C68 | 0x80010C68 | V1 | 100 / – | V3 | 100 % of 0 | 2 | 2/2 |
| func_80011104 | 0x80011104 | V1 | 32 / – | V1 | 75 % of 11 | 2 | 6/6 |
| func_800114C0 | 0x800114C0 | V1 | 29 / – | V1 | 74 % of 14 | 2 | 6/7 |
| func_80011848 | 0x80011848 | V1 | 25 / 1/1 | V1 | 25 % of 2 | 64 | 1/1 |
| func_80014198 | 0x80014198 | V1 | 50 / – | V3 (3 HWONLY excl.) | 82 % of 7 | 2 | 6/6 |
| func_800143C0 | 0x800143C0 | V1 | 100 / – | V3 | 100 % of 0 | 2 | 1/1 |
| func_800148F8 | 0x800148F8 | V1 | 50 / 8/8 | V1 | 50 % of 1 | 6 | 8/8 |
| func_8001558C | 0x8001558C | V1 | 56 / – | V3 | 100 % of 9 | 21 | 6/6 |
| func_80015D68 | 0x80015D68 | V1 | 15 / – | V3 | 95 % of 10 | 3 | 8/8 |
| func_80015F28 | 0x80015F28 | V1 | 44 / 5/8 | V3 | 100 % of 8 | 23 | 8/8 |
| func_8001605C | 0x8001605C | V1 | 70 / – | V3 | 100 % of 10 | 9 | 7/7 |
| func_800164D0 | 0x800164D0 | V1 | 59 / 8/8 | V3 | 100 % of 11 | 5 | 8/8 |
| func_800171C0 | 0x800171C0 | V1 | 70 / 6/6 | V1 | 70 % of 5 | 64 | 6/6 |
| func_8001729C | 0x8001729C | V1 | 75 / 6/6 | V3 | 100 % of 8 | 12 | 6/6 |
| func_80017644 | 0x80017644 | V1 | 61 / 6/7 | V3 | 100 % of 9 | 19 | 6/7 |
| func_800178B0 | 0x800178B0 | V1 | 52 / 25/38 | V3 | 96 % of 26 | 2 | 5/6 |
| func_80017D38 | 0x80017D38 | V1 | 78 / 4/7 | V3 | 98 % of 27 | 64 | 6/7 |
| func_8001897C | 0x8001897C | V1 | 67 / 8/8 | V3 (2 HWONLY excl.) | 100 % of 3 | 64 | 8/8 |
| func_80018D40 | 0x80018D40 | V1 | 42 / – | V3 | 83 % of 6 | 23 | 5/6 |
| func_8001A270 | 0x8001A270 | V1 | 12 / 1/2 | V2 | 94 % of 17 | 26 | 5/7 |
| func_8001B154 | 0x8001B154 | V1 | 75 / 2/2 | V3 (2 HWONLY excl.) | 100 % of 4 | 64 | 2/2 |
| func_8001B9F8 | 0x8001B9F8 | V1 | 26 / 1/6 | V3 (28 HWONLY excl.) | 100 % of 36 | 28 | 6/6 |
| func_8001C19C | 0x8001C19C | V1 | 50 / 2/3 | V3 | 100 % of 1 | 21 | 3/3 |
| func_8001DDE0 | 0x8001DDE0 | V1 | 66 / 6/7 | V3 | 86 % of 22 | 64 | 7/7 |
| func_8001E0E0 | 0x8001E0E0 | V1 | 73 / 7/7 | V1 | 73 % of 11 | 36 | 7/7 |
| func_8001E440 | 0x8001E440 | V1 | 50 / 1/1 | V3 (3 HWONLY excl.) | 80 % of 4 | 23 | 1/1 |
| func_8001E50C | 0x8001E50C | V1 | 69 / 7/8 | V3 (3 HWONLY excl.) | 85 % of 8 | 27 | 7/8 |
| func_8001E9B0 | 0x8001E9B0 | V1 | 70 / 6/6 | V1 | 70 % of 5 | 64 | 6/6 |
| func_8001FA18 | 0x8001FA18 | V1 | 60 / 6/7 | V3 | 100 % of 5 | 10 | 7/7 |
| func_8001FAE4 | 0x8001FAE4 | V1 | 50 / 4/7 | V3 | 92 % of 6 | 20 | 6/7 |
| func_80021F84 | 0x80021F84 | V1 | 72 / 5/6 | V3 (3 HWONLY excl.) | 100 % of 14 | 4 | 6/6 |
| func_80022874 | 0x80022874 | V1 | 71 / 6/6 | V3 (2 HWONLY excl.) | 100 % of 8 | 16 | 6/6 |
| func_80022CD4 | 0x80022CD4 | V1 | 75 / 5/8 | V3 (4 HWONLY excl.) | 100 % of 14 | 4 | 7/8 |
| func_800230B0 | 0x800230B0 | V1 | 75 / 8/8 | V3 (1 HWONLY excl.) | 100 % of 2 | 4 | 8/8 |
| func_8002321C | 0x8002321C | V1 | 33 / 2/2 | V3 | 100 % of 3 | 9 | 8/8 |
| func_800233B0 | 0x800233B0 | V1 | 42 / 5/6 | V3 (4 HWONLY excl.) | 100 % of 6 | 6 | 6/6 |
| func_80023564 | 0x80023564 | V1 | 70 / 3/3 | V3 (4 HWONLY excl.) | 100 % of 10 | 6 | 3/3 |
| func_80023BDC | 0x80023BDC | V1 | 38 / 3/6 | V3 (2 HWONLY excl.) | 93 % of 8 | 4 | 6/6 |
| audio_queue_process | 0x8008A77C | V1 | 50 / 4/7 | V3 | 100 % of 19 | 4 | 7/7 |
| dma_wait_complete | 0x8008AA40 | V1 | 56 / 3/6 | V1 | 69 % of 8 | 3 | 5/6 |
| audio_channel_setup | 0x80094888 | V1 | 64 / 6/6 | V3 | 100 % of 7 | 12 | 7/7 |
| audio_volume_pan | 0x80094C28 | V1 | 67 / 3/7 | V3 | 100 % of 9 | 5 | 5/5 |
| audio_fade_control | 0x800953CC | V1 | 42 / 1/6 | V3 | 100 % of 6 | 22 | 8/8 |
| audio_effect_setup | 0x80095800 | V1 | 62 / 7/7 | V3 | 100 % of 4 | 6 | 7/7 |
| audio_timing_sync | 0x80095924 | V1 | 50 / 8/8 | V3 | 100 % of 2 | 6 | 8/8 |
| audio_dma_sync | 0x80097470 | V1 | 50 / – | NOMUT | 100 % of 1 | 42 | – |
| audio_task_complete | 0x800974EC | V1 | 50 / 5/8 | V3 | 100 % of 7 | 26 | 8/8 |
| audio_frame_update | 0x800B0C48 | V1 | 79 / 8/8 | V3 | 93 % of 7 | 22 | 8/8 |
| sound_bank_unload | 0x800B10D4 | V1 | 31 / 5/8 | V2 | 92 % of 13 | 20 | 5/8 |
| tire_sound_update | 0x800B338C | V1 | 72 / 7/8 | V3 (3 HWONLY excl.) | 100 % of 9 | 26 | 7/8 |
| voice_stop_2 | 0x800B4738 | V1 | 75 / 6/8 | V3 | 100 % of 2 | 21 | 8/8 |
| audio_bus_mix | 0x800B4818 | V1 | 42 / – | V3 | 92 % of 20 | 19 | 6/6 |
| sound_loop_set | 0x800B574C | V1 | 38 / 6/6 | V3 | 100 % of 4 | 64 | 8/8 |
| func_800B59F0 | 0x800B59F0 | V1 | 77 / – | V3 | 100 % of 22 | 64 | 8/8 |
| audio_doppler_full | 0x800B61FC | V1 | 54 / – | V3 | 89 % of 14 | 25 | 6/6 |
| audio_doppler_calc | 0x800B6788 | V1 | 76 / 4/6 | V3 (3 HWONLY excl.) | 100 % of 20 | 7 | 5/6 |
| audio_mixer_main | 0x800BA7C4 | V1 | 69 / – | V3 | 91 % of 16 | 17 | 7/8 |
| audio_interrupt_handler | 0x800BB140 | V1 | 16 / – | V1 | 33 % of 31 | 3 | – |
| func_800E7D0C | 0x800E7D0C | V1 | 75 / 1/1 | V3 | 100 % of 2 | 40 | 1/1 |
| func_800F7F3C | 0x800F7F3C | V1 | 71 / 2/7 | V3 | 94 % of 33 | 64 | 4/5 |
| func_80010A40 | 0x80010A40 | V2 | 84 / 20/28 | V3 (3 HWONLY excl.) | 84 % of 11 | 3 | 4/5 |
| func_80010DD8 | 0x80010DD8 | V2 | 100 / – | V3 (1 HWONLY excl.) | 100 % of 2 | 2 | 5/5 |
| func_80012D18 | 0x80012D18 | V2 | 82 / 5/7 | V3 (16 HWONLY excl.) | 82 % of 46 | 33 | 6/7 |
| func_800154A4 | 0x800154A4 | V2 | 100 / 5/7 | V3 | 100 % of 3 | 64 | 7/7 |
| func_800162AC | 0x800162AC | V2 | 88 / 3/4 | V3 | 100 % of 8 | 4 | 4/4 |
| func_80018E6C | 0x80018E6C | V2 | 100 / 2/4 | V2 | 100 % of 1 | 64 | 3/4 |
| func_800198C8 | 0x800198C8 | V2 | 92 / 4/7 | V3 | 92 % of 6 | 64 | 6/7 |
| func_80019AD4 | 0x80019AD4 | V2 | 86 / 6/8 | V3 (4 HWONLY excl.) | 93 % of 9 | 30 | 7/8 |
| func_8001B29C | 0x8001B29C | V2 | 100 / 6/8 | V2 | 100 % of 4 | 23 | 6/8 |
| func_8001B3A0 | 0x8001B3A0 | V2 | 100 / 6/8 | V2 | 100 % of 4 | 23 | 6/8 |
| func_8001B4A4 | 0x8001B4A4 | V2 | 100 / 4/8 | V2 | 100 % of 4 | 23 | 4/8 |
| func_8001B7C0 | 0x8001B7C0 | V2 | 100 / 6/8 | V2 | 100 % of 4 | 24 | 6/8 |
| func_8001C3CC | 0x8001C3CC | V2 | 93 / 3/7 | V2 | 93 % of 7 | 64 | 3/7 |
| func_8001C508 | 0x8001C508 | V2 | 83 / 5/7 | V3 | 83 % of 3 | 64 | 7/7 |
| func_8001DC08 | 0x8001DC08 | V2 | 100 / 6/8 | V3 | 100 % of 11 | 64 | 8/8 |
| func_8001F13C | 0x8001F13C | V2 | 88 / 2/5 | V3 | 89 % of 57 | 27 | 4/5 |
| func_800218CC | 0x800218CC | V2 | 100 / 6/8 | V2 | 100 % of 3 | 64 | 6/8 |
| func_80021D5C | 0x80021D5C | V2 | 83 / 4/6 | V3 | 100 % of 3 | 5 | 6/6 |
| func_800223D0 | 0x800223D0 | V2 | 100 / 4/7 | V2 | 100 % of 2 | 8 | 5/7 |
| func_8002279C | 0x8002279C | V2 | 83 / 5/7 | V3 | 100 % of 3 | 5 | 6/7 |
| func_800239A4 | 0x800239A4 | V2 | 80 / 2/4 | V3 | 90 % of 5 | 5 | 4/4 |
| music_track_control | 0x80095528 | V2 | 100 / 3/5 | V3 (6 HWONLY excl.) | 100 % of 8 | 4 | 5/5 |
| engine_sound_sync | 0x80098AE4 | V2 | 80 / 4/8 | V2 | 80 % of 20 | 64 | 4/8 |
| audio_start | 0x800A48C8 | V2 | 100 / 5/7 | V2 | 100 % of 1 | 24 | 5/7 |
| func_800B08FC | 0x800B08FC | V2 | 100 / 5/8 | V3 | 100 % of 3 | 41 | 7/8 |
| func_800B0A88 | 0x800B0A88 | V2 | 100 / 3/6 | V2 | 100 % of 3 | 41 | 4/6 |
| engine_sound_update | 0x800B2DF8 | V2 | 83 / 6/8 | V2 | 88 % of 47 | 37 | 5/8 |


## 4. What the designed states test, and the rows applied

**UNTESTED (52; the game never enters most of them).** Each function got a writing state on two dumps:
sample / bank tables with stale entries past the end (kills `<` -> `<=`), teardown chains in the state "audio thread
already stopped" (0x800382CD = 0, 0x80038292 = 0, 0x800382CC = 0) so the callbacks *(0x80038000 + 4k) run without a
thread switch, real voice handles from the list at 0x80050C50 for the emitter -> voice functions, a layer table
patched into the empty lookup 0x8003CE20 so func_80019F48 starts real voices, the sequence-request paths of
func_80019490 (copy, stop modes 1 / 2 / 3 locked and unlocked, next-id chain, option build).

**VACUOUS (19).** States where the ROM writes: the release / yield helpers (func_80011074, func_800110C4,
func_800118C0, func_80011CD8) stop on both sides at osYieldThread 0x80010110 (`stopat=80010110:1`) after their
writes; designed emitter lists, routes and keyed tables for the rest.

**V1 (61).** More varied contexts and the missing outcomes: one designed sequencer track for func_80017D38, keymap
programs for func_8001A270 (the keymap id is program >> 16 including the 0x4000 type bits), every option flag of the
song start func_800178B0, a listener list so func_8001C860 computes a non-zero volume (func_8001DDE0), the boot path's
second dump from the new session `tools/audio/b15/audio15_boot.txt` (13 functions; thread starters stop at their first
osStartThread), the results sort func_800F7F3C in all three modes with ties and signed keys. The rumble thread
`audio_queue_process` 0x8008A77C runs in the oracle's `loop` mode: stopped at its 3rd / 5th osRecvMesg, osMotorInit /
osMotorStart / osScAddClient stubbed (Controller Pak SI is hardware) and their argument sequence compared; pads 0..3,
request clamp, pattern table, every retry path, the queue-creation path.

**V2 (27).** Survivors read from the mutation archive and killed with sharper states, e.g. func_80010A40: the
allocator redirected to ROM func_80014C18 so osAiSetNextBuffer's flag 0x8002C3C0 shows which buffer each call got;
func_8001DC08: +inf just before the entry; func_8001F13C: maxinst == class limit and an empty level whose 0xFF head
read signed; music_track_control: 0.787362, just below an integer, kills both 127.0 constant mutants.

**HWONLY rows applied (+92, all `written`, tagged "batch 15 lane A, docs/107"), approved classes only:**

| class (owner rule) | rows | functions |
|---|---|---|
| float->int overflow arm (2026-11-13) and the arms reachable only through it | 42 | func_80014D30 3, func_8001CCDC 15, func_80011104 6, func_800114C0 9, func_80014198 3, func_8001E440 3, func_8001E50C 3 |
| explicit trap proven unreachable, const / guard / range (2026-11-11) | 47 | func_8001B9F8 28 (time = andi 0xFFFF, 0 -> 1), func_8001B154 2, func_8001897C 2 (divisor *0x8004F800 has one writer, func_8001C1D8, whose only chain passes the constant 0x5622), func_80022CD4 4, func_80023564 4, func_800233B0 4, func_800230B0 1, func_80023BDC 2 |
| never-taken outcome of a constant-trip-count loop (2026-11-13) | 3 | tire_sound_update (loop-entry guards after constant loops) |

Each row carries its proof (setting instruction addresses, constants, the dominating guard). `report.py` excludes a
row only while the oracle left that outcome uncovered.

**NOOUT rows (+4, `tools/port/data/noout.tsv`, checked with `tools/port/empty.py`):** func_800146AC (`jr ra; move
v0,zero`: constant 0, one reader), func_80014CFC / func_80014D08 (argument home-slot stores only, like func_80100D24),
func_80096288 (`beqz a2; nop; jr ra; nop`: no load, store or call, v0 / f0 untouched: identity). Every port agrees in
every context.

## 5. What stays not done (33), and why

**Equivalent survivors only (owner ruling needed; NOMUT covers only functions with no killable mutant).** Each has
>= 80 % branches and every remaining survivor is shown equivalent:

| function | kill | why the survivors are equivalent |
|---|---|---|
| func_8001B29C / B3A0 / B7C0 (6/8), func_8001B4A4 (4/8) | | u8 -> s8 of bytes passed to func_80020610, which masks every argument with `andi 0xff` (0x80020614..34) |
| func_8001C3CC | 3/7 | `>` -> `>=` after `position != stored`; the rest are arguments of osWritebackDCache (no RDRAM effect) |
| func_800218CC | 6/8 | `< 8` -> `<= 8` / `< 16` -> `<= 16` write 0xFF bytes the second loop sets to 0xFF anyway |
| func_80018E6C | 3/4 | a 9th func_80018D40 call can never find a context still active (each search inactivates the first live match) |
| func_800223D0 | 5/7 | at the boundaries 0 / 65535 both versions store the same value (0, 0x7FFF8000) |
| func_8001A270 | 5/7 | u8 -> s8 of the pan byte under the `& 0x80 == 0` guard; `pan < 0` vs `<= 0` (0 either way) |
| sound_bank_unload | 5/8 | the brightening of colours 32..63 is overwritten by the fades that follow |
| func_80019194 | 6/8 | u8 -> s8 of the channel byte passed to func_8001B9F8 (u8 parameter) |
| audio_start | 5/7 | the stored `temp + 8` word 0x80149438 is overwritten with 0 before return |
| func_800B0A88 | 4/6 | s16 -> u16 of object handles, which are indices < the object count (never >= 32768) |
| func_800177EC, func_80017824 | 0/1 | u8 -> s8 of a byte the ROM callee 0x80020610 masks with `andi 0xff` (tested with 0x85 / 0xC0) |
| func_8001CCC0 | 0/1 | `> 16383` -> `>= 16383`: both return 16383 at 16383 (compiles differently, so not NOMUT) |
| engine_sound_sync | 4/8 | 2 survivors equivalent (`f20 < 0` vs `<=`: never -0.0; `f22 < -1` vs `<=`: -1 either way); best possible 6/8 = 75 % |
| engine_sound_update | 5/8 | s16 -> u16 of the scene action (only used when > 0; -1 never matches a u16 id); best possible 6/8 = 75 % |

**Outcomes no single-thread oracle can take (proposed rows in `tools/port/data/hwonly_proposed.tsv`, owner call):**
func_80014140 and func_80011848 (spin on a counter / flag only another thread changes; mipsi would hang),
dma_wait_complete (retrace-task busy wait on the scheduler's current task; 5 rows -> V3 at 100 %, 5/6 kill),
audio_interrupt_handler (33 %, 17/62 with 11 HWONLY: it is really the car-slot shuffle + model load; every full run
blocks in the REF at eret 0x8000D294 after the first lock 0x800BAF98, also with `inject=` of 64 messages; designable
only up to the lock, `stopat=800BAF98:1`).

**Value-range / constant outcomes that are not traps (proposed rows, owner call; they would move 7 more to V3):**
the IDO u32 -> float `bgez` fix-up on a value >= 0 by range (func_8001E0E0 x6 -> V3, func_800148F8 -> V3,
func_800114C0, func_8001E440), the `bltz` after a float -> u32 conversion that did not trap (func_80011104 x2 -> V3,
func_800114C0 x3, func_80014198), constants (func_800114C0 `sltiu` of the constant 0x310 -> V3 with the rows above,
func_80014198 rate 0x5622), callee constant returns (func_80010840 and func_800108E0: func_800143C0 / func_80014434
only return 0 -> V2), pointer non-null tests inside constant 8 / 64-trip loops (func_8001E9B0 -> V3, func_800171C0 ->
V3), a repeated test dominated by the same test (func_8001FAE4, audio_frame_update: both V3 already), a switch
default no caller can reach (func_80023BDC, V3 already), IDO 4x-unroll paths of a loop of at most 4 trips
(audio_channel_priority, V3 already).

**Oracle features missing (shared tool, not changed):**
- `__osContRamWrite` (V1, 73 %): every osRecvMesg is answered by `inject=`, but the oracle requires both sides to
  stop at a further osRecvMesg; the post-DMA status decode returns without one, so those outcomes can never be
  compared. Needs "both sides returned normally after the injected messages" as a pass. (Controller Pak family: no
  host replacement yet, docs/070.)
- `inflate_io_wait` (UNTESTED): with a queued message and the PI manager inactive (0x8002C380 = 0) the whole body runs
  and RDRAM is identical, but the ROM returns the next buffer in t1 (callers read t1) and the port returns it as its C
  value; the oracle compares v0 and has no IPA return-register map, so every line FAILs on "ret DIFFERENT". No lines
  committed. (See the lzss_decode note in sec. 1.)
- func_80014C40 (VACUOUS): its only effect is osWritebackDCache(buffer, 2 n), a cache operation with no RDRAM effect.
  Proposed NOOUT, not applied: the body has a call, which the NOOUT rule's examples do not cover (owner call).

## 6. Proposals for the owner

1. NOMUT for functions whose every surviving mutant is shown equivalent (sec. 5 table: 16 functions; the two engine-sound functions also have killable survivors and top out at 75 %).
2. The proposed rows of `tools/port/data/hwonly_proposed.tsv` (46): thread-only spins / busy waits, value-range
   fix-ups, conversion-success sign tests, constants through callers, pointer tests in constant loops.
3. An oracle option for inject= lines whose both sides return normally, and an IPA return-register map (t1).
4. NOOUT for func_80014C40 (a lone osWritebackDCache).

## 7. Tooling

- `tools/coverage/reachmap.py evidence --build-dir DIR --parts wave1,wave2/musyx`: replaces only those parts' rows
  in `data/evidence.tsv` (header must match), records the build per part in `evidence.meta.json`, keeps
  `data/dispatch.tsv`. Lets a lane that ran only some oracles refresh the snapshot without blanking the others.
- Lane helpers (gitignored, `dumps/b15a/`): `ev.sh` / `ev1.sh` (one case file through the musyx / ported evidence
  oracle, newly covered outcomes vs the baseline), `evpatch.sh GCB NAMES` (refresh a build copy's musyx evidence rows
  and branch lists for NAMES with every audio15 case file added, so `mutgate_w2.py --names` runs without a full
  test.sh; rewrites the copy's `objs.txt`, without which mutgate's coverage link fails on duplicate objects),
  `apply_hwonly.py` (approved-class filter of the proposed rows), `table.py` (sec. 3).
- Notes: `gamecore/frontend/fixtures/title.bin.gz` and the m64ctl / m64-content `.bin` dumps are word-swapped on disk
  (the oracle de-swaps by the boot word), so perturbation targets must be chosen through the oracle, not by reading
  the file. Harvest captures whose sound call blocks (eret 0x8000D294) work with the sound flag s8 0x8010FFC0 cleared.

## 8. Gates and re-run

- `GC_BUILD_DIR=/tmp/b15A-final W2_EV_JOBS=2 W2_JOBS=2 GC_MAX_JOBS=2 sh gamecore/wave2/musyx/test.sh`: PASS (oracle
  287/466 functions, 0 FAIL; evidence 375 VALIDATED, 0 FAIL, 41,096/41,096 differentials; mixer 23 passed, 7/7
  mixer mutants).
- `GC_BUILD_DIR=/tmp/b15A-final GC_MAX_JOBS=2 sh gamecore/ported/test.sh`: PASS (0 FAIL).
- `python3 tools/coverage/reachmap.py report`: live 1664, done 1185, gaps 384, thin V3 158 (+22: small functions with
  < 3 counted mutants, e.g. one-branch helpers at 1/1 or 2/2).
- Not run by this lane: the other suites of `gamecore/run_all.sh`, the playable / app / side-by-side gates (no game or
  port code changed: case files, data rows and one reporting option only).

```
sh dumps/b15a/base.sh                                   # GC_BUILD_DIR=/tmp/b15A-base: musyx + ported tests, report.py
GC_BUILD_DIR=/tmp/b15A-x python3 tools/port/mutgate_w2.py musyx --per 8 --names ...    # after evpatch.sh on a copy
GC_BUILD_DIR=/tmp/b15A-x python3 tools/port/mutgate.py --per 8 --names ...             # wave 1
python3 tools/coverage/reachmap.py evidence --build-dir /tmp/b15A-final --parts wave1,wave2/musyx
python3 tools/coverage/reachmap.py report
```
