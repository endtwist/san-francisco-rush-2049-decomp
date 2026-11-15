# 119 — final pass, lane A: audio and the DEFLATE decoder

Scope (brief of the final pass): every live, not-done function of subsystem `audio` (18) plus the libultra VACUOUS
row (osAiSetFrequency), and the 13 live not-done `inflate` rows: the 11 UNPORTED DEFLATE internals (live because
the RAM-source entry 0x8000697C is called by 0x800CBE08, docs/106 sec. 3) and the two V2 compressor functions
func_800AA028 / func_800AA224. Rules: docs/080 (V1 / V2 / V3), docs/056 sec. 9 and the owner decisions at its end.

## 1. Result

Scope 32 live rows (audio 18 + osAiSetFrequency + inflate 13): **30 now done (all V3), 2 not done** (1 V1, 1 V2),
each with the precise reason in sec. 7. Live inventory done (`reachmap.py report` on the tree merged with main):
**1579 (main at merge, 89b083d) -> 1631**: the 30 of this scope plus 22 rows of other lanes whose committed
evidence on main had not yet been folded into levels.tsv; no function moved down (checked row by row against
main's levels.tsv). The scope's evidence rows were patched into main's evidence.tsv one by one from the final build
(/tmp/fA-final), so the other lanes' newer rows of the same parts are kept. Port bugs: no wrong
result in code that ships (every compared line identical in every oracle); one latent hang fixed: three generated
audio ports had busy waits that never yielded to the other threads (sec. 7).

| group | before | after |
|---|---|---|
| audio + osAiSetFrequency (19) | V1 9, V2 6, UNTESTED 2, VACUOUS 2 | **V3 17**; V1 1, V2 1 |
| DEFLATE internals (11) | UNPORTED 11 | **V3 11** (ported, registered, gated) |
| func_800AA028 / func_800AA224 | V2 2 | **V3 2** |

**DEFLATE decoder: 11 UNPORTED -> 11 V3.** The ROM's decoder is now ported 1:1 from the disassembly
(`gamecore/boot/boot_inflate.c`), registered in production (`boot_install()` adds `boot_inflate_entries[]`, the
same path as every boot-lane port; `reachmap.production_port()` sees the `E(...)` table), validated ROM-vs-C on a
real emulator entry capture plus 1,800 designed streams, mutation-tested, and gated on real game data
(`gamecore/boot/test/inflate_check.c`, sec. 4). No port bug: every compared line is identical (0 FAIL).

## 2. The ported decoder (per-function table, read by tools/coverage/lane_evidence.py)

It is gzip 1.2.4's inflate.c (Mark Adler) built by IDO, with three N64 changes: the bit buffer is filled 16 bits
at a time (two bytes, low first), Huffman tables come from a bump allocator over one block (no free; the pool is
reset), and output goes straight to memory (back references read the output, no window). The levels.tsv names are
an old guess; the roles are in the second column. Oracle: `oracle_boot` (REF = the ROM in mipsi, CAND = the C
port with every callee as ROM code, all 8 MB + v0 compared). Dumps: the ghost2 emulator entry capture of
0x8000697C (dumps/fA/caps, results screen, real heap) and dumps/m64ctl/c1.bin. Mutation: `mutate_boot.py --file
boot_inflate.c --funcs F --targets T` (every mutant, not a sample). Branch outcomes are % of 2 x conditional
branches of the ROM code.

| function | addr | role | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|
| inflate_flush_window | 0x80004D50 | huft_pool_init(base, size) | 352/352 | no cond. branch | 3/3 = 100% | V3 |
| huft_alloc | 0x80004D6C | pool bump allocator | 916/916 | no cond. branch | 4/4 = 100% | V3 |
| huft_build | 0x80004D98 | Huffman table builder | 1070/1070 | 83/90 = 92.2% | 218/238 = 91.6% (3 eq) | V3 |
| inflate_free_window | 0x80005464 | inflate_codes(tl, td, bl, bd) | 1362/1362 | 50/58 = 86.2% | 86/89 = 96.6% | V3 |
| inflate_stored | 0x8000595C | stored block | 1092/1092 | 20/24 = 83.3% | 22/23 = 95.7% | V3 |
| inflate_fixed | 0x80005B7C | fixed-Huffman block | 394/394 | 18/21 = 85.7% (3 HWONLY excluded; 18/24 raw) | 62/69 = 89.9% | V3 |
| inflate_dynamic | 0x80005D44 | dynamic-Huffman block | 2042/2042 | 84/98 = 85.7% | 162/174 = 93.1% | V3 |
| inflate_block | 0x800064D4 | block header dispatch | 2830/2830 | 16/18 = 88.9% | 20/23 = 87.0% | V3 |
| inflate_loop | 0x80006678 | blocks until the last | 364/364 | 4/4 = 100% | 9/10 = 90.0% | V3 |
| inflate_read_bits | 0x800066D4 | inflate_refill: wait DMA, swap 4 KB buffers | 16/16 | 6/6 = 100% | 29/29 = 100% | V3 |
| inflate_entry_alt | 0x8000697C | inflate_ram(src, len, dst) | 971/971 | no cond. branch | 15/15 = 100% | V3 |

The shared NEEDBITS helpers (`bi_word`, `bi_need`) were mutated on their own: 11/11.

## 3. Method and what stays uncovered

**Inputs.** `gamecore/boot/test/gen_cases_inflate.py` has a small DEFLATE encoder and writes, at test time (never
committed), stored / fixed / dynamic streams with exact edge cases: empty and 65535-byte stored blocks, nlen
mismatch, block type 3, lengths 3 / 258, distances 1..32768 (byte loop for <= 8, memcpy for > 8), symbols 286 /
287 and distance codes 30 / 31 (e 99), a single distance code with its empty slot hit, incomplete / over-subscribed
literal, distance and code-length codes, nl 287 / nd 31, repeat codes 16 / 17 / 18 past the end, distance and
literal codes up to 15 bits (three-level tables), plus Python-zlib streams of six data kinds x five level /
strategy settings and full-flush multi-block streams. Three families aim at the bit-buffer state:
- **residues:** a fixed (or dynamic, 1-bit EOB / 9-bit lbits) block of j = 0..15 literals before a dynamic / stored
  / fixed block moves the bit count at the next block's entry through every value (k >= 16 makes inflate_stored
  skip its first NEEDBITS);
- **splits:** the first L bytes (every even L of the head) at src, the rest in input buffer A with toggle = 1: the
  decoder runs out of input inside each NEEDBITS and continues through the refill exactly as on the cartridge;
- **designed globals:** stale bit buffer / count at the loop's entry, a stale pool count, the refill's two toggles.

**Inner functions** are entered from ROM-made states: `pre=0x8000697C:ADDR:N` runs the ROM's inflate_ram on the
designed input until the N-th arrival at ADDR (sec. 5). Lines whose stream never reaches the N-th arrival are
INVALID (the pre-run did not reach it) and are not counted; that is most of the "invalid" figures in the log.

**Uncovered outcomes (all shown impossible, none excluded except the 3 HWONLY rows):**
- NEEDBITS loop-backs: after `k += 16` the test `k < n` with n <= 16 can never hold again (huft_build caps every
  table at 16 bits); 0x8000655C, 0x800065E0, 0x800059FC, 0x80005A78, 0x80005B10, 0x80005558, 0x80005600,
  0x800056C8, 0x8000574C, 0x800057F4, 0x80005888, 0x80005DF0, 0x80005E74, 0x80005EE8, 0x80005F90, 0x800060E4,
  0x8000619C, 0x80006264, 0x80006324.
- inflate_stored 0x80005A24: skipping the second NEEDBITS(16) needs k >= 32, but k <= 31 after any NEEDBITS.
- value ranges: nb = (b & 15) + 4 >= 4 (0x80005F28), n = nl + nd >= 258 (0x8000607C), repeat counts >= 3 / 11
  (0x800061D0, 0x8000629C, 0x8000635C), copy length >= 3 (0x800058E0).
- callee guarantees: inflate_codes returns only 0 or 1 (0x80005D0C, 0x80006480 never negative); huft_build of the
  constant fixed lengths returns 0 / 1 (0x80005C60, 0x80005CD8); huft_alloc never returns 0 from a live pool
  (0x800051F8); the j / i scans of huft_build cannot run off c[] (0x80004EF0, 0x80004F20, 0x800050F8).
- inflate_codes 0x80005820 (a third distance-table level reached on the second step) and huft_build 0x80005274 /
  0x800053E8 / 0x80005360 (double sub-table steps, backup by two levels) need distance codes of 13+ bits used in
  one block; the skewed streams reach 15-bit codes but not this combination. Coverable in principle, not needed.
- **HWONLY (approved class: constant-trip loops, 2026-11-13), 3 written rows in tools/port/data/hwonly.tsv:**
  inflate_fixed's loop-entry guards 0x80005BC0 / 0x80005BE4 / 0x80005C08 (each loop exits at a constant: 144,
  256, 280, so the next guard is always true).

**Surviving mutants (none counted as equivalent):** huft_build's frame offsets of c / x / u (moving a local array
inside the shadow frame changes nothing observable: the tables it builds are identical), the memset length 0x44
-> 0x45 (zeroes one more stack byte), stores of *t / *m on the c[0] == n path (callers never read them there),
`f`-loop details whose result j is the same, `q == 0` (alloc never 0); inflate_dynamic's NEEDBITS(n) -> n+1 (a
word fetched one call earlier: same bits), `n < i + j` -> `<=` at the exact end, `r < 0 ? r : 1` (never negative);
inflate_fixed's 288 -> 289 / `<=` (the 289th length is never read), the pool resets on the error paths (the
fixed tables never fail); inflate_block's NEEDBITS(1) -> 2 and the e store (inflate_loop's e slot is re-read);
inflate_codes `e > 16` -> `>=` (e == 16 is a literal, the loop body is skipped by the next test), `dd < -8` ->
`<= -8` / `-9` (memcpy and the byte loop give the same bytes for non-overlapping distance 8 / 9); inflate_loop's
read of its e slot at sp+0x25. Each function is >= 80 % without any of them.

## 4. Gates on real data (`gamecore/boot/test.sh`)

- `oracle_boot` on the generated cases (16,026 lines, 0 FAIL) after the boot suite's own cases_boot.txt.
- `inflate_check` (new): every DEFLATE resource of the game's resource table (134, method 2; the compressed
  stream from the ROM, a development input, length measured with zlib) inflated through inflate_ram with **all 11
  functions in C**: output = the shipped resources-folder file byte for byte (15,213,936 bytes) and all 8 MB =
  the ROM decoder's, except the freed table pool (heap alloc / free stubbed to one fixed block on both sides; see
  the note below). Then the real RAM-path call of the ghost2 session (0x800CBE08 at the results screen, 0x654
  compressed bytes -> 0x996F): C = ROM on all 8 MB, real heap. Both PASS.

Note (not a bug): huft_build copies its stack temporary `struct huft r` whole into the tables; two padding bytes
and the unused half of r.v are whatever the stack slot held. With one function in C (the oracle) the slot holds
the same bytes on both sides and the pool matches; with every function in C the slot never held the ROM's saved
registers, so in 4 of 134 resources those dead bytes differ. Nothing reads them (the decoder reads e, b and the
used half of v) and the block is freed on return.

## 5. Tool changes (boot oracle; kept minimal)

`gamecore/boot/test/oracle_boot.c`:
- `load=ADDR:FILE[;ADDR:FILE]`: file bytes into RDRAM on both sides (the generated streams; `$BOOT_LOAD_DIR`).
- `pre=ENTRY:ADDR[:N]`: a ROM-made entry state: ENTRY (with `args=`) runs in mipsi until the N-th arrival at ADDR;
  that RDRAM + stack is the snapshot and the target is called with the registers / stack words found there, at
  that sp. An entry capture made by the ROM itself from a designed input.
- stub value sequences `ADDR:V0|V1|..`: the k-th call returns Vk (the refill's osRecvMesg spin: a message
  arriving after k polls; counters reset for each side).
- six option tokens per line (was four); 11 new targets `inf_*`.
`gamecore/boot/test/mutate_boot.py`: boot_inflate.c targets; its cases come from `$BOOT_INFLATE_CASES`.
`gamecore/boot/test.sh`: generates the inflate inputs, runs them, builds and runs `inflate_check`.
`boot_inflate.c` is added to the explicit source lists of tools/playable/run, tools/gate/standalone.sh and
tools/standalone/equiv.sh (they compile boot_adapters.c). `tools/coverage/lane_evidence.py` reads sec. 2 above.

## 6. func_800AA028 / func_800AA224 (deflate compressor, wave 1)

zlib's `_tr_tally` (0x800AA028) and `longest_match` (0x800AA224), the compressor the game uses when saving
(compress() with level 9; wave-1 generated ports). Both had 100 % / 98 % branches and only the mutation bar open
(6/8, 4/6). `gamecore/ported/test/cases_gate_fA.txt` (36 capture lines on the coverage/3 fixture, deflate state at
0x80385920, designed fields at the target's entry): the full-buffer return (last_lit == lit_bufsize - 1) and one
short of it; the 4096th tally with level 9 and the estimate both ways, matches == last_lit / 2 and one below, level
2 / 3, and dyn_dtree[30] (an internal node of the previous tree) set, which the `dcode < 30` loop must not count;
lookahead below / equal to nice_match. Result: **func_800AA028 V3 (100 % of 7, 8/8), func_800AA224 V3 (100 % of
21, 5/6)**; the remaining survivor `nice_match > lookahead` -> `>=` assigns the same value when they are equal.

## 7. Audio

The audio half was worked by a helper of this lane (its branch worktree-agent-aa880525121e0ddf9 is merged here;
its last run was finished here: the WIP vehicle lines for func_800E05F0 and the func_800E0050 equivalent were
validated in the final build, on the tree merged with main). Levels from `tools/port/report.py` on the final build /tmp/fA-final (musyx, vehicle,
loop and ported suites run in full; mutation `--per 8` for the scope; archive in tools/port/data/mutation/).

| function | addr | part | before | branch outcomes | kill | after |
|---|---|---|---|---|---|---|
| inflate_io_wait | 0x80004A10 | wave2/musyx | UNTESTED | 100 % of 3 | 3/3 | V3 |
| osAiSetFrequency | 0x8000BF00 | wave2/musyx | VACUOUS | 100 % of 9 | 4/5 | V3 (5 HWONLY excluded) |
| __osContRamWrite | 0x8000F680 | wave2/musyx | V1 | 100 % of 15 | 6/6 | V3 |
| func_80010840 | 0x80010840 | wave2/musyx | V2 | 100 % of 2 | 3/3 | V3 (1 HWONLY excluded) |
| func_800108E0 | 0x800108E0 | wave2/musyx | V2 | 100 % of 2 | 3/3 | V3 (1 HWONLY excluded) |
| func_80014C40 | 0x80014C40 | wave2/musyx | VACUOUS | no branch | 1/1 | V3 |
| func_8001C3CC | 0x8001C3CC | wave2/musyx | V2 | 93 % of 7 | 6/6 | V3 |
| engine_sound_sync | 0x80098AE4 | wave2/musyx | V2 | 82 % of 20 | 6/6 | V3 |
| audio_interrupt_handler | 0x800BB140 | wave2/musyx | V1 | 96 % of 31 | 6/6 | V3 (12 HWONLY excluded) |
| leaderboard_update | 0x800BF148 | wave1 | V2 | 100 % of 1 | 1/1 | V3 |
| func_800C8918 | 0x800C8918 | wave2/loop | UNTESTED | 83 % of 6 | 4/4 | V3 |
| func_800D6160 | 0x800D6160 | wave2/loop | V1 | 100 % of 6 | 8/8 | V3 |
| func_800E0050 | 0x800E0050 | wave2/vehicle | V1 | 82 % of 28 | 6/6 | V3 |
| func_800E05F0 | 0x800E05F0 | wave2/vehicle | V1 | 90 % of 25 | 8/8 | V3 |
| func_80011848 | 0x80011848 | wave2/musyx | V1 | 100 % of 2 | 1/1 | V3 |
| func_80014140 | 0x80014140 | wave2/musyx | V1 | 100 % of 2 | 2/2 | V3 |
| func_8001E940 | 0x8001E940 | wave2/musyx | V1 | 50 % of 1 | 1/1 | **V1** |
| dma_wait_complete | 0x8008AA40 | wave1 | V1 | 94 % of 8 | 5/5 | V3 |
| engine_sound_update | 0x800B2DF8 | wave1 | V2 | 88 % of 47 | 6/8 | **V2** |

(Before = this branch point's levels.tsv; func_800E0050 / func_800E05F0 had been reported V1 there.)

**How:** shared oracle features in `gamecore/ported/rt/oracle.c` (+ `mipsi.c/h`): `ret=REG` (inflate_io_wait returns
the next input buffer in t1, which callers read), `logcall=ADDR/N` (osWritebackDCache's address and length are now
compared on both sides: func_80014C40 / func_8001C3CC, as the owner required), `stub=` on direct / entry lines,
`mmiolog=1` (hardware-register stores compared: osAiSetFrequency), `recvpatch=` and the empty-poll value `E` for
`inject=`, and both-sides-return inject lines counted as passes (__osContRamWrite); case files
`cases_designed_audio16.txt` in wave2/musyx, vehicle, loop and `gamecore/ported/test/cases_gate_audio16.txt`;
reviewed equivalents (15 rows) in `tools/port/data/mutation/equivalent_manual.tsv`; HWONLY rows of approved classes
(osAiSetFrequency's divide / overflow traps, audio_interrupt_handler's constant loop guard).

**Busy waits (func_80011848, func_80014140, dma_wait_complete): covered, not excluded.** Each spins on a value only
another thread changes. With main's `spin=` oracle option (lane P, docs/118: the waited-on value is written at the
N-th ROM read / the port's N-th `pp_spin()`), the other thread is modelled identically on both sides and the wait
outcomes are compared, so no exclusion is needed (the rows stay in hwonly_proposed.tsv only as history). The three
generated ports had empty wait loops that never yield: they are now overrides calling `pp_spin()` once per pass
(`gamecore/ported/overrides/dma_wait_complete.c`, `gamecore/wave2/musyx/overrides/func_80011848.c`,
`func_80014140.c`; manifest / sources.mk updated by hand, no regen). In the real game the boot kernel's spin hook
lets the other threads run; before, a port reaching one of these waits with the value set would have hung (a
latent production bug, never hit by the gates). dma_wait_complete's wait re-reads only sc->cur (0x8002EB5C): the
ROM keeps the task word 0x8002AFA0 in v0, so `spin=` targets sc->cur (`cases_gate_fA_spin.txt`;
`cases_designed_audio16_spin.txt` for the two musyx waits).

**Still not done, and why:**
- func_8001E940: its one branch's other outcome is the `break 7` trap of `value << 16 / rate`; rate = tempo * 24 *
  512 / 240 from song data, 0 only for tempo 0, so the trap is data-dependent (not provably unreachable); proposed.
- engine_sound_update (6/8 = 75 %): the survivors read the scene action as u16 instead of s16 (lines 399 / 401 of
  the generated port). They differ only for a negative action, where the mutant calls listener_position_set
  (0x800B2D20) with it; whether that call can change memory was not shown, so they are not listed as equivalent.
  The other 6 are killed; 88 % of 47 branches.

## 8. Gates and reproduction

| gate | result |
|---|---|
| `gamecore/boot/test.sh` (boot cases + inflate cases + lzss_check + inflate_check + 600-field smoke) | PASS (inflate 16,026 lines 0 FAIL; inflate_check 134/134 + ghost2; smoke 0 stubs) |
| `gamecore/wave2/musyx/test.sh`, `vehicle/test.sh`, `loop/test.sh`, `gamecore/ported/test.sh` | PASS (0 FAIL) |
| mutation: mutgate_w2 musyx / vehicle / loop, mutgate wave1 (scope names), mutate_boot boot_inflate.c | sec. 2, 6, 7 |
| playthrough gate (`tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources`) | 6/6 PASS, 0 stubs |
| `tools/playable/run --modes` (same resources) | PASS (11 modes, 0 stubs) |
| `tools/gate/no_rom.sh --strict` | PASS (51,833 cartridge accesses from named resources, 0 ROM reads) |
| `reachmap.py evidence --build-dir /tmp/fA-final --parts wave1,wave2/musyx,wave2/vehicle,wave2/loop`, `report` | live 1664, done 1631 (main 1579); scope rows patched row by row into main's evidence.tsv |

Development data (gitignored, main checkout): `dumps/fA/caps/` (ghost2 emulator entry captures of 0x8000697C,
0x800CBE08 and 0x800066D4, from `B13A_TARGETS=8000697C,800CBE08,800066D4 B13A_TAG=fA python3
dumps/b13a/emucap.py ghost2`, renamed `fA_ghost2_*` so the oracle's dump cache cannot collide).

```
GC_BUILD_DIR=/tmp/fA-final bash gamecore/boot/test.sh                     # boot + inflate cases + inflate_check
python3 gamecore/boot/test/gen_cases_inflate.py OUT OUT/cases.txt          # the inputs alone
BOOT_LOAD_DIR=OUT python3 gamecore/boot/test/mutate_boot.py ORACLE OUT/cases.txt --file boot_inflate.c --funcs bi_inflate_dynamic --targets inf_dynamic
sh /tmp/fA-final.sh                                                        # musyx, vehicle, loop, ported + scope mutation + report + boot
python3 tools/coverage/reachmap.py evidence --build-dir /tmp/fA-final --parts wave1,wave2/musyx,wave2/vehicle,wave2/loop
python3 tools/coverage/reachmap.py report
```
Note for re-runs: `report.py` prefers a build dir's `mutation_gate.json` over the archive; after a `--names` run
that file holds only those functions, so move it aside (the archive in tools/port/data/mutation/ has every entry
merged by mutarchive) before `report.py`, or every other function of the part drops to V2.
