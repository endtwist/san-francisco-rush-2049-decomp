# 096 — lane B, batch 13: per-function evidence for the 92 LANE-class functions

Batch 13, lane B. Input: the 92 rows of `tools/coverage/data/levels.tsv` whose class was **LANE** (a lane
claimed correctness, but no per-function evidence record existed), listed in `dumps/b13b/lane92.tsv`
(local). Goal: real per-function evidence, as high as it honestly goes (docs/056 levels, docs/080 method).
The work was started by an earlier agent of this lane and resumed from its files in `dumps/b13b/`.

## 1. Method

- **Oracle.** The boot lane's ROM-vs-C oracle `gamecore/boot/test/oracle_boot.c` (docs/072): the ROM function
  runs in mipsi and the hand port runs natively on the same real emulator state (dumps/m64ctl, front-end
  fixtures) plus designed pokes. A differential passes only when all 8 MB of RDRAM and v0 are identical. Stubbed
  callees are logged with their arguments on both sides. The renderer lane's hand ports were tested with
  `tools/render/rdl_frame_oracle` in `call=` mode instead (ROM in mipsi vs the **production** dispatch, all 8 MB).
- **V2 bars.** Contexts from ≥ 2 distinct real dumps. ROM-side conditional-branch outcomes ≥ 80 %, counted by the
  oracle's `-c` coverage: `oracle_boot` itself, and `dumps/b13b/cov_frame_oracle.c` for the frame oracle (same
  opcode classes). HWONLY exclusions (docs/056 sec. 9) appear as "V3 (n HWONLY excluded)". Rows are in
  `dumps/b13b/hwonly-written.patch`.
- **V3 bar.** Mutation kill ≥ 80 %. All operator sites in the port's C body are mutated, not only executed
  lines, so the rate is a lower bound.
  - Boot: `dumps/b13b/mut_boot_perfn.py` uses the same mutants as `gamecore/boot/test/mutate_boot.py` (imported).
    Each mutant runs only against the oracle targets whose port can reach the mutated body in the file's static
    call graph, and every target is run without fail-fast. That gives a per-target kill ("killed" = that target
    FAILs). The "own body" figure counts only mutants inside the target's top-level port function.
  - Renderer: `dumps/b13b/mut_live_perfn.py` mutates one function body with `tools/render/mutate_live.py`'s
    operators, build and link, against that function's own case file.
- **Recording.** Per-function rows in sec. 2–3 carry the level token. `tools/coverage/lane_evidence.py` reads them
  once `dumps/b13b/lane_evidence-docs096.patch` is applied (sec. 5). Rows in sec. 4 carry no level token.

### 1.1 Harness fixes in this lane's files

- `mutate_boot.py ranges()` took a forward declaration as the definition. The 5 scheduler bodies of
  `boot_sched.c` with prototypes were left unmutated (fixed by the earlier agent of this lane).
- `mutate_boot.py ranges()`: a one-line definition `void f(void) { ...; }` ran to the next `}` line, so
  `bv_time_enable` absorbed `bv_time_disable` and `bv_deadline_set`. The same happened to the one-line helpers of
  `boot_players.c` / `boot_mode.c` (`pl_sub0`, `obj_id`, `lang`, `copy_ident`, `enabled`, ...). These were
  attribution errors only: no mutant was lost.
- `mutate_boot.py` can now mutate a production source outside gamecore/boot (`PATHS`, `defs()`):
  `gamecore/ported/hand/audio_adapters.c`. `oracle_boot.c` `#include`s it unless `BOOT_ORACLE_NO_AUDIO` is
  defined, so `gamecore/boot/test.sh` needs no change.
- New cases in `gen_cases_boot.py`:
  - `vi_mode_tick`: VI calls stubbed and logged, 16-bit hsync mask, +0x2C pointers, a countdown whose low byte is 0.
    Its kill rate went from 13/22 to 22/22.
  - clock-state cases for `deadline_set` / `deadline_add` / `time_enable` / `time_disable`.
  - `ai_next` (osAiSetNextBuffer).
  - a second-dump replay for single-dump targets (earlier agent).
  - `lzss_wrap` / `inflate_wrap` (earlier agent).
  Total: 2,250 -> 2,340 case lines.

## 2. Boot oracle: 58 LANE functions -> V3

Oracle run: `dumps/b13b/oracle_summary.txt`, open outcomes in `dumps/b13b/branches_unexecuted.txt`. No
differential failed. 3 INVALID lines belong to targets outside this list (`obj_create16`, `fe_mode` line 2199,
REF fault). Mutation: `dumps/b13b/mut_{A,B,C,D}.jsonl`, summarised in `dumps/b13b/perfn_summary.tsv`. Each
target's kill includes the mutants of the bodies it reaches. The "own body" figure is in brackets.

Names are the `levels.tsv` registry labels. Several are wrong (for example 0x80097798 is the resource request
and 0x800C8B8C is gfx init); the target column gives the port.

| function | addr | oracle target | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| `osCreateScheduler` | 0x80000450 | create_sched | 2 | 6/6 | no cond. branch | 80/80 = 100% (own body 80/80) | V3 |
| `__scSchedule` | 0x80000780 | main_cmd | 2 | 11/11 | 12/12 | 36/42 = 86% (own body 36/42) | V3 |
| `__scHandleRetrace` | 0x80000880 | on_retrace | 10 | 20/20 | 8/8 | 27/27 = 100% (own body 27/27) | V3 |
| `__scHandleRSP` | 0x80000950 | handle_rsp | 2 | 26/26 | 15/16 | 49/59 = 83% (own body 40/44) | V3 |
| `__scHandleRDP` | 0x80000ACC | handle_rdp | 2 | 8/8 | 5/6 | 26/29 = 90% (own body 13/14) | V3 |
| `__scTaskReady` | 0x80000BA4 | task_ready | 2 | 16/16 | 8/8 | 9/10 = 90% (own body 9/10) | V3 |
| `__scExecTask` | 0x80000C54 | task_complete | 2 | 19/19 | 12/12 | 25/30 = 83% (own body 25/30) | V3 |
| `__scAppendList` | 0x80000D6C | append_list | 2 | 44/44 | 12/12 | 34/35 = 97% (own body 34/35) | V3 |
| `__scExec` | 0x80000E20 | exec | 2 | 18/18 | 18/18 | 42/48 = 88% (own body 42/48) | V3 |
| `__scHandlePreNMI` | 0x80000F88 | yield | 2 | 4/4 | 2/2 | 11/13 = 85% (own body 11/13) | V3 |
| `__scScheduleCore` | 0x80000FE8 | schedule | 2 | 190/190 | 40/42 | 108/117 = 92% (own body 102/107) | V3 |
| `viTickStart` | 0x80001350 | tick_start | 2 | 4/4 | no cond. branch | 12/12 = 100% (own body 12/12) | V3 |
| `viEnableAccum` | 0x800013C0 | time_enable | 2 | 6/6 | no cond. branch | 2/2 = 100% (own body 2/2) | V3 |
| `viDisableAccum` | 0x800013DC | time_disable | 2 | 6/6 | no cond. branch | 1/1 = 100% (own body 1/1) | V3 |
| `viScheduleTick` | 0x800014F0 | deadline_set | 2 | 10/10 | no cond. branch | 9/9 = 100% (own body 9/9) | V3 |
| `viAddTicks` | 0x8000153C | deadline_add | 2 | 10/10 | no cond. branch | 6/6 = 100% (own body 6/6) | V3 |
| `display_update` | 0x800015F0 | mode_build | 3 | 17/17 | 18/18 (6 HWONLY excluded; 18/24 raw) | 164/177 = 93% (own body 164/177) | V3 (6 HWONLY excluded) |
| `viewport_setup` | 0x80001B44 | viewport | 2 | 64/64 | 4/4 | 66/73 = 90% (own body 66/73) | V3 |
| `display_mode_tick` | 0x80001D60 | vi_mode_tick | 3 | 23/23 | 6/6 | 22/22 = 100% (own body 22/22) | V3 |
| `get_tv_offset` | 0x80001DFC | vi_mode_index | 2 | 6/6 | 4/4 | 6/6 = 100% (own body 6/6) | V3 |
| `dma_queue_init` | 0x80002540 | lock_init | 2 | 4/4 | no cond. branch | 8/9 = 89% (own body 8/9) | V3 |
| `dma_wait` | 0x80002598 | lock_take | 2 | 12/12 | 6/6 | 17/17 = 100% (own body 17/17) | V3 |
| `dma_signal` | 0x8000262C | lock_give | 2 | 4/4 | no cond. branch | 2/2 = 100% (own body 2/2) | V3 |
| `lzss_decompress` | 0x80002660 | lzss_wrap | 3 | 21/21 | 2/2 | 6/6 = 100% (own body 6/6) | V3 |
| `inflate_decompress` | 0x800026C0 | inflate_wrap | 3 | 21/21 | 2/2 | 6/6 = 100% (own body 6/6) | V3 |
| `audio_frame_sync` | 0x80097798 | res_request | 2 | 34/34 | 13/14 | 52/61 = 85% (own body 52/61) | V3 |
| `brake_light_update` | 0x800A6244 | title_pos | 3 | 48/48 | 12/12 | 79/82 = 96% (own body 79/82) | V3 |
| `hud_setup` | 0x800C8B8C | gfx_init | 2 | 26/26 | 24/24 | 144/167 = 86% (own body 133/153) | V3 |
| `func_800E73D8` | 0x800E73D8 | pad_read | 10 | 35/35 | 24/24 | 108/115 = 94% (own body 108/115) | V3 |
| `game_loop` | 0x800FD464 | game_loop | 10 | 72/72 | 27/30 | 77/86 = 90% (own body 77/86) | V3 |
| `func_8038A400` | 0x8038A400 | fe_title | 3 | 18/18 | 38/38 | 64/79 = 81% (own body 64/79) | V3 |
| `func_8038F454` | 0x8038F454 | fe_after | 2 | 12/12 | 26/30 | 73/88 = 83% (own body 73/88) | V3 |
| `unl_cheat_code_step` | 0x8038F648 | fe_seq | 2 | 18/18 | 16/16 | 32/34 = 94% (own body 32/34) | V3 |
| `func_8038F744` | 0x8038F744 | fe_row | 3 | 35/35 | 6/6 | 9/10 = 90% (own body 9/10) | V3 |
| `func_8038F79C` | 0x8038F79C | fe_menu_update | 4 | 51/51 | 54/54 | 282/288 = 98% (own body 255/259) | V3 |
| `func_8038FFD8` | 0x8038FFD8 | fe_menu_enter | 5 | 19/19 | 12/12 | 181/181 = 100% (own body 175/175) | V3 |
| `func_80390418` | 0x80390418 | fe_menu | 2 | 44/44 | 80/80 | 150/166 = 90% (own body 119/130) | V3 |
| `func_80394564` | 0x80394564 | fe_pl_rows | 3 | 33/33 | 33/34 | 105/112 = 94% (own body 105/112) | V3 |
| `func_80394834` | 0x80394834 | fe_pl_pads | 3 | 14/14 | 28/28 | 55/55 = 100% (own body 51/51) | V3 |
| `func_803949CC` | 0x803949CC | fe_pl_leave | 3 | 9/9 | 12/12 | 47/48 = 98% (own body 47/48) | V3 |
| `func_80394B00` | 0x80394B00 | fe_pl_enter | 3 | 65/65 | 37/40 | 111/115 = 97% (own body 107/111) | V3 |
| `func_80395E24` | 0x80395E24 | fe_pl_taken | 2 | 288/288 | 10/10 | 10/10 = 100% (own body 10/10) | V3 |
| `func_80396EE8` | 0x80396EE8 | fe_pl_oth4 | 2 | 72/72 | 8/8 | 7/7 = 100% (own body 0/0) | V3 |
| `func_80396F44` | 0x80396F44 | fe_pl_oth3 | 2 | 72/72 | 8/8 | 6/7 = 86% (own body 0/0) | V3 |
| `func_80396FA0` | 0x80396FA0 | fe_pl_choose | 3 | 167/167 | 183/194 | 198/232 = 85% (own body 132/159) | V3 |
| `func_80397AD8` | 0x80397AD8 | fe_pl_entry | 3 | 18/18 | 26/26 | 223/233 = 96% (own body 211/221) | V3 |
| `func_80397FFC` | 0x80397FFC | fe_pl_setup | 3 | 22/22 | 26/30 | 114/115 = 99% (own body 111/112) | V3 |
| `func_8039842C` | 0x8039842C | fe_players | 3 | 63/63 | 100/102 | 152/155 = 98% (own body 142/145) | V3 |
| `func_80399394` | 0x80399394 | fe_mode_en | 3 | 51/51 | 4/4 | 12/12 = 100% (own body 12/12) | V3 |
| `func_803993EC` | 0x803993EC | fe_mode_anim | 3 | 19/19 | 41/42 | 162/174 = 93% (own body 152/163) | V3 |
| `func_803998C0` | 0x803998C0 | fe_mode_setup | 3 | 22/22 | 10/10 | 162/163 = 99% (own body 152/153) | V3 |
| `func_80399D10` | 0x80399D10 | fe_mode | 2 | 105/105 | 65/66 | 101/104 = 97% (own body 79/81) | V3 |
| `func_8039A2A0` | 0x8039A2A0 | fe_startup | 5 | 32/32 | 18/18 | 65/67 = 97% (own body 65/67) | V3 |
| `func_803A6A28` | 0x803A6A28 | fe_start_text | 4 | 16/16 | 4/4 | 46/48 = 96% (own body 46/48) | V3 |
| `func_803ADDA8` | 0x803ADDA8 | fe_menu_draw3d | 3 | 14/14 | 26/26 | 121/122 = 99% (own body 104/105) | V3 |
| `func_803AE1C0` | 0x803AE1C0 | fe_menu_screen | 4 | 15/15 | 18/18 | 105/105 = 100% (own body 92/92) | V3 |
| `func_803AE51C` | 0x803AE51C | fe_after_text | 4 | 8/8 | 2/2 | 41/44 = 93% (own body 41/44) | V3 |
| `func_803AF744` | 0x803AF744 | fe_title_text | 4 | 16/16 | 16/16 | 74/85 = 87% (own body 74/85) | V3 |

`display_update` 0x800015F0 (`bv_mode_build`): 6 HWONLY outcomes are excluded, method `written`. They are the
two IDO float->unsigned sequences (0x80001850 / 0x80001884 and 0x8000195C / 0x80001990). Their retry arm needs
FCSR flag bits from an out-of-range `cvt.w.s`. On the R4300 that conversion raises the unmaskable Unimplemented
Operation exception, which libultra routes to the panic path, so the arm is never reached alive. mipsi models
the fault the same way (rt/mipsi.c `round_mode`). Raw coverage is 18/24. Without the exclusion this row would
be V1 (75 % < 80 %).

Mutation survivors are listed per target in `perfn_summary.tsv`. They are mostly:
- constant +1 on RDRAM addresses whose two bytes hold the same value in every state;
- `<` <-> `<=` at loop bounds the states never reach;
- deletions of stores of a value already present.
None is below the 80 % bar.

## 3. Hand ports outside gamecore/boot

### 3.1 osAiSetNextBuffer 0x8000BE70 (audio lane, `gamecore/ported/hand/audio_adapters.c`)

Tested in the boot oracle as target `ai_next`: 3 dumps (c1, rdram_race, a1), with hdwrBugFlag 0 / 1 / 0x80 and
five buffer geometries. A second set stubs `osVirtualToPhysical` with its argument logged, because the DMA start
address otherwise reaches only AI_DRAM_ADDR (MMIO in the ROM, a host variable in the port).

The only open outcome is 0x8000BE84 fallthrough: `__osAiDeviceBusy` returning 1 means an AI_STATUS MMIO bit
that the emulator never sets. The port has no busy path (audio lane: the single caller only queues when the
FIFO has room). No HWONLY is needed.

| function | addr | oracle target | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| `osAiSetNextBuffer` | 0x8000BE70 | ai_next | 3 | 72/72 | 5/6 = 83 % | 11/11 = 100 % | V3 |

### 3.2 Renderer lane hand ports (rdl_frame_oracle `call=`)

Case files: `dumps/b13b/cases_<fn>.txt`. Each is the `call=` lines of `tools/render/cases_live.txt`, every one
replayed on the second pair dump (race_t1_a <-> race_t2_a), plus designed lines:
- clock: the three early returns, a negative time, a large time;
- scenery: no box list; eye above / below / beyond the box; zero counts; exact box faces; two-box points where
  the later box wins or does not; eyes where the dy term decides; all 19 track indices (every jump-table case
  and mask table).

The designed scenery eyes come from `dumps/b13b/scenery_eyes.py`, which reads the dumps' box lists.

Coverage: `dumps/b13b/cov_live.txt` (cov_frame_oracle). HWONLY rows for 0x8010761C and 0x8009EBC0 are the
mechanical `tools/port/hwonly.py classify` result (IDO divide traps with constant divisors). They are added to
`hwonly-written.patch` because `hwonly.py scan` only scans the gate's uncovered lists; see sec. 5. Mutation logs:
`dumps/b13b/mut_live_*.log` / `.json`.

| function | addr | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|
| `hud_race_clock` | 0x8010761C | 2 | 18/18 | 42/44 (32 HWONLY excluded; 42/76 raw) | 153/188 = 81 % | V3 (32 HWONLY excluded) |
| `sprintf_wrapper / fcvt_wrapper` | 0x800B4360 | 2 | 22/22 | no cond. branch (11/11 insns) | 11/12 = 92 % | V3 |
| `text_printf / music_tempo_adjust` | 0x800BE9E8 | 2 | 12/12 | no cond. branch (18/18 insns) | 17/19 = 89 % | V3 |
| `trk_scenery_cull` | 0x8009EBC0 | 2 | 88/88 | 39/43 (1 HWONLY excluded; 39/44 raw) | 99/120 = 82.5 % | V3 (1 HWONLY excluded) |

`trk_scenery_cull` survivors (21) include 9 in the port's host-only defensive arms (track_render.c lines 77-84), which have no ROM
counterpart: a track index >= 19 prints STUB and returns, because the ROM reads an uninitialised stack slot
there (0x8009ED98 taken, never run alive), and there is an unknown jump-table target. The others are `<` / `<=`
on box faces whose equality the f32 states do not separate, the initial `best = -1` / counter constants
(lines 50-52, no state distinguishes them), and bit 0 of the scenery node flag mask (line 95). The 2 outcomes 0x8009ED28 / 0x8009ED30 are the IDO divide-overflow test of a divide that
`hwonly.py` could not prove ("unproven"), so they stay in the denominator. The track >= 19 arm (0x8009ED98
taken) also stays in.

## 4. What is left, and why (no level claimed)

These remain LANE in `levels.tsv` (or should be reclassified) for the reasons given. None of them has a port
whose behaviour could be compared with the ROM's on real states.

| function(s) | addr(s) | finding |
|---|---|---|
| thread bodies: `entrypoint`, `__scMain`, `main` (boot_main), `idle_thread_entry`, `game_init` (main thread), `audio_thread_entry` (game thread), `brake_force_apply` (loader thread), `render_thread_entry` (sim thread) | 0x80000400, 0x8000063C, 0x800020F0, 0x800021A4, 0x80002238, 0x800024FC, 0x800AC75C, 0x800E7808 | blind spots (docs/083 class f): entered once at boot or loop forever, with an `eret` / thread switch inside. The oracle runs functions that return. The evidence is the boot smoke (600 fields, `gamecore/boot/test.sh`) and the callees validated above. Open: a bounded-step REF/C comparison up to the first blocking call |
| inflate internals: `__write_exponent`, `inflate_flush_window`, `huft_alloc`, `huft_build`, `inflate_free_window`, `inflate_stored`, `inflate_fixed`, `inflate_dynamic`, `inflate_block`, `inflate_loop`, `inflate_read_bits`, `inflate_entry_alt` | 0x80004878 .. 0x8000697C | **no C port exists.** The endpoint `inflate_rom` 0x80006814 (`bsp_inflate_rom`) serves decoded bytes from the resources folder, so none of this ROM code runs in production and nothing per-function can be compared. These are not "lane-claimed correct" functions: they are replaced by an endpoint. Proposed class: endpoint-replaced (like the shims). `inflate_entry` 0x80006814 itself is the endpoint |
| `lzss_decode` | 0x80004AFC | endpoint. `test/lzss_check.c` compares all 48 LZSS resources with the ROM decoder: bytes, return value and both globals identical. That is end-to-end evidence on one state (c1), not per-function V-level |
| `inflate_entry` | 0x80006814 | endpoint, as above (code images and DEFLATE resources from the resources folder). No ROM-decoder cross-check exists yet (an `inflate_check` like lzss_check is the open item) |
| `__setfpcsr` | 0x800049F0 | `ctc1 a0, $31`: CPU state with no memory effect. The port is a no-op by design (the runtime models FPE traps). Nothing observable to compare: host policy |
| `osYieldThread` | 0x80010110 | audio lane host thread policy (each host thread body runs to completion; the ROM context-switches). By construction the port is not ROM-equal. Proposed class: shim |
| `func_800A1C6C`, `func_800A1DD4` | 0x800A1C6C, 0x800A1DD4 | **class is stale.** Hand ports exist in `gamecore/modes/pak.c` (`pak_dirty_next` / `pak_dirty_mark`, 500 random mipsemu diff cases each, gamecore/modes/STATUS.md) but are **not registered** in production. `gamecore/ported/STUBS.md` lists 0x800A1DD4 as a statically reachable unported callee (loud stub). Production runs a stub here. Fix: register the pak.c ports (hand adapter, integration) and validate them in an oracle on real states |
| `func_803968C0` | 0x803968C0 | **class is stale.** No port is registered; `boot_players.c` `pl_sub3` reaches it through `pp_call`, so it is a loud stub in production. The ROM's players sub-state 3 needs a port |
| `unl_circuit_progress` | 0x8039B120 | `gamecore/unlocks/cheats.c` port, checked against the ROM on 600 synthetic states (`gamecore/unlocks/test/oracle.c`). It is **not registered** in production: `gamecore/frontend/fe10_ptcir.c` (lane A, new this batch) calls it through `CV(0x8039B120)`, which hits a stub. Needs registration, then real-state contexts |
| `ovl2_empty_8038A400` | 0x8038A400 (ovl2) | image B body is `jr ra; nop` and the C body (`battle_core.c b_8038A400`) is empty. `tools/port/empty.py` disqualifies it twice: (1) the only `jal` site (0x800FD26C, game loop) is followed by `b 0x800FD3F8`, but `scan_after` treats `b` (beq $0,$0) as conditional and finds a v0 read on the dead fall-through 0x800FD280 (fix: `dumps/b13b/empty-b-unconditional.patch`; with it, no caller reads v0); (2) 0x8038A400 is address-taken, so the 39 `jalr` sites that read v0 disqualify it. All 7 address-taken uses (0x800A0F9C, 0x800A1270, 0x800A12FC, 0x800A1368, 0x800C8FE4, 0x800C9028, 0x800C90A0) are the overlay load base passed to the loader / clear loop, never a call target. EMPTY by written argument only; the tool's rule stands, so no claim |

## 5. Counts, patches, reproduction

**Counts (92 LANE functions):**
- **63 -> V3**: 58 boot-oracle functions (sec. 2), osAiSetNextBuffer (sec. 3.1), and 4 renderer hand ports
  (sec. 3.2). 3 of them rest on HWONLY exclusions: `display_update` 6, `hud_race_clock` 32, `trk_scenery_cull` 1.
- **29 stay LANE**, reasons in sec. 4:
  - 8 thread bodies (blind spots);
  - 12 inflate internals with no port, plus the 2 decompressor endpoints;
  - 2 host-policy functions (`__setfpcsr`, `osYieldThread`);
  - 4 whose class is stale: really unported or unregistered in production (`func_800A1C6C`, `func_800A1DD4`,
    `func_803968C0`, `unl_circuit_progress`);
  - the ovl2 empty function (EMPTY by written argument only).

**Patches for integration** (`dumps/b13b/`):
- `lane_evidence-docs096.patch`: `tools/coverage/lane_evidence.py` reads docs/096 secs. 2–3 as a level table.
  Without it, none of the 63 claims reaches `levels.tsv`.
- `hwonly-written.patch`: 39 rows for `tools/port/data/hwonly.tsv`:
  - 6 `written` rows (the `display_update` float->unsigned arms), which `hwonly.py scan` keeps;
  - 33 mechanical rows for 0x8010761C / 0x8009EBC0. `scan` rebuilds these only for functions in the gate's
    uncovered lists, so run it with `--addrs 8010761C,8009EBC0` or keep the rows.
- `empty-b-unconditional.patch`: `tools/port/empty.py scan_after` treats `b` (beq $zero,$zero) as unconditional.
  It is a false-positive fix and may turn other DISQUALIFIED jr-ra-nop bodies into EMPTY; re-run
  `tools/port/report.py`.

**Reproduce:**
```
cd gamecore/boot/test && python3 gen_cases_boot.py > cases_boot.txt      # 2,340 lines
sh dumps/b13b/run_oracle.sh                                               # boot oracle + coverage (one slot)
sh dumps/b13b/run_mut.sh X boot_sched.c boot_vi.c --jobs 3                # per-function mutation (one slot)
python3 dumps/b13b/mut_boot_perfn.py audio_adapters.c --out dumps/b13b/mut_E.jsonl
python3 dumps/b13b/mut_boot_summary.py dumps/b13b/oracle_summary.txt gamecore/boot/test/cases_boot.txt dumps/b13b/mut_{A,B,C,D,E}.jsonl
make -C gamecore/render GC_BUILD_DIR=/tmp/b13b-g oracle                   # then build dumps/b13b/cov_frame_oracle.c alike
COV=8010761C:4D0 NAME=hud_race_clock cov_frame_oracle dumps/b13b/cases_hud_race_clock.txt -q
python3 dumps/b13b/mut_live_perfn.py rdl_hud_race_clock dumps/b13b/cases_hud_race_clock.txt --build /tmp/b13b-g
python3 dumps/b13b/mut_live_perfn.py trk_scenery_cull dumps/b13b/cases_trk_scenery_cull.txt --src gamecore/track/track_render.c
```
The `dumps/b13b/` case files for the frame oracle are local, as `dumps/` is. To track them, copy them to
`tools/render/` (renderer lane).

**Port bugs found:** none. Every differential of the 63 functions is identical. Findings that are not port
bugs:
- the stale LANE class of 4 functions that production really stubs (sec. 4);
- the `empty.py` `b`-as-conditional false positive;
- the two `mutate_boot.py` range bugs (sec. 1.1).
