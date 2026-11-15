# 128 — cleanup lane Z: track_render_process 0x800A377C (the Controller Pak poll)

Scope: 1 function, the last live function not done (docs/125 sec. 6, docs/117). Rules: docs/056 sec. 9 and the owner
decisions appended to it; levels as in docs/080; shipped-port check on (docs/126, docs/127).

## 1. Result

| | before (main 739f68f) | after |
|---|---|---|
| track_render_process level | V1 | **V3** |
| branch outcomes (ROM, 67 branches) | 29 / 134 = 22 % | **127 / 134 = 95 %** (no exclusion rows) |
| differentials (evidence oracle) | 68 / 68 | **128 / 128** (60 new designed lines, all PASS) |
| contexts | the non-pak captures | + 4 pak-session captures (pakcreate 0 / 10, rumble 0 / 1, ghost2 0, pakhotplug 0 / 11) |
| mutation (`mutgate_w2.py ui --names track_render_process --per 40`) | 2 killed, 3 survived | **28 / 29 = 97 %** (1 reviewed equivalent, 1 survivor) |
| `reachmap.py report` done | 1663 / 1664 | **1664 / 1664** (V3 1391 [109 HWONLY excluded] + EMPTY 7 + NOMUT 120 + NOOUT 7 + REPLACED 139), shipped-port audit: 0 non-reviewed findings |

No other function changed class (`levels.tsv`: one row differs).

## 2. Route chosen, and why

The poll's outcomes depend on what the pak library returns (osPfsInitPak with or without pfs->queue set, a
different pack ID, osMotorInit / osMotorStop, osPfsFreeBlocks, the per-note call 0x8000A520), on the error
callback *0x80144008 (it writes the two retry bytes through pointers) and on the note flush 0x800A21A4.

- **Chosen: small MIPS routines poked into free RDRAM, driven by one script table**, on the real pak-session entry
  captures. Both sides run them (the REF ROM code calls them by jal; the C port reaches the same ROM addresses
  through `pp_call`, which runs ROM code in mipsi), so every line compares the ROM function itself on scripted
  library results. It needs no new oracle machinery: existing `poke=` (wave-2 form), `patch=`, `logcall=`, `os=1`.
- `stub=` alone cannot do it: osPfsInitPak must store into the caller's OSPfs (the queue word decides NOPACK at
  0x800A3A00; the ID decides "same pak" / "other pak"), the callback must store the retry bytes, and a stub returns
  one constant per line while the poll calls the library several times per run (retries, 16 notes).
- The boot-path pak model (boot_pak.c) is production machinery for a whole game run; inside the oracle the ROM
  library would have to drive the SI hardware model on the REF side as well; far more machinery, and it would
  still not reach the error arms (a healthy emulated pak returns 0).

**The "512-character case-line limit" (docs/125 sec. 6) does not exist on the path these lines take.**
`cases_gate_harvest_*.txt` lines are read only by the shared evidence driver `gamecore/ported/rt/oracle.c`
(`tools/port/w2_evidence.sh`), whose line buffer is 131072 bytes and whose `poke=` / `patch=` buffers are 65536
(over-long is an error). The `char line[512]` docs/125 quotes is `load_known()` (the known-failures reader); the
batch copy `support/oracle_w2.c` (1400-byte lines) reads only the generated `cases.txt`. So no limit was raised
and no oracle code changed. The longest new line is 3333 characters.

### The routines (gamecore/wave2/ui/test/gen_cases_z.py)

Code at 0x807F0000.. (zero in every pak capture; checked), cursor 0x807F0FF0, table 0x807F1000 (4 words an
entry, consumed in call order by all routines). Entered by `j ROUTINE; nop` poked over the first two words of:

| routine | entered from | entry | effect |
|---|---|---|---|
| INITPAK | osPfsInitPak 0x80009C10 | {v0, setq, idword, -} | v0 = status; setq: pfs->queue = a0 (as the library does once __osPfsGetStatus succeeded); idword: pfs->id word 0 (another pak) |
| RET | osMotorInit 0x8000A194, osMotorStop 0x8000A2F0, osPfsFreeBlocks 0x8000B240, 0x8000A520, the note flush 0x800A21A4 | {v0, -, -, -} | returns v0 |
| CB | the callback pointer 0x80144008 (patched) | {-, b, c, addr} | *(sp+0x10) = b (retry byte sp+0x135), *(sp+0x14) = c (sp+0x136), byte 0 at addr if nonzero (the record's +1, as the dialog does when the pak is given up) |

osMotorInit / osMotorStop are in the batch's `os_stubs.txt`; a `logcall=` hook on an address replaces the stub
hook and lets the code there run, so the poked routine runs and the call is logged into the compared call-log page.
Logged calls: InitPak a0, MotorInit a0, MotorStop, FreeBlocks a0-a1, 0x8000A520 a0-a2, flush a0-a1 (arguments that
point into the frame are left out: REF and CAND frames sit at different addresses).

## 3. Port bug found and fixed

**0x800A3DC8 `lw t0, 0x4D68(t0)`: the same-pak note scan read the port's note-list head as a byte.** The port had
`pp_ld_u8(0x80144D68 + 16 * port)`, so with an open note the scan started at address 0x80 (top byte of
0x80144D5C) and the C side faulted. Fixed in `gamecore/wave2/ui/{overrides,gen}/track_render_process.c`
(`pp_ld_u32`). Designed line (first `PC10` line of gen_cases_z.py: pakcreate capture 10, the real open note and list,
+1 / +A cleared, InitPak 0 with the same ID): **failed before** (`CAND fault: bad address (0x00000080)`), **passes
after**. Production reached it only with a pak re-initialised while a note handle was open.

## 4. Designed lines (cases_gate_harvest_z.txt, 60, all PASS)

Generated by `python3 gamecore/wave2/ui/test/gen_cases_z.py` (the case list is at the end of that file). They
cover: poll disabled; one port only (0x8011EAE8 = 0 / 1); the block_9 / block_19 record-flag arms (+1 +2 +3 +4 +6 +7
+A +B, the 0x800A3640 / 0x800A3724 calls); InitPak NOPACK-by-queue, CONTRFAIL, NEW_PACK, ok; DEVICE / ID_FATAL with
osMotorInit ok (+6 set / cleared) or failing (arg1 set; the callback 10 / 11 / 12 / 13 chains: given up, +5, retry
with InitPak again, osMotorStop ok / failing); same pak (note scan over the real list and over a designed 3-node list:
no handle, length 0, clean, dirty byte; +7; +8 with an empty list); other pak; the pak moved from port 1 (list of two
handles re-pointed, old slot words cleared, port 1 idle / busy / busy with +5); port 1 holding another pak; the flush
failing / ok / ok with +8 (InitPak again); the 16-note read (0x8000A520 ok / failing, handles with and without an
extension, on port 0 and port 1); the bytes after the four records untouched; two lines with the shadow stack below
PP_STACK_TOP filled with 0xA5 on both sides (the port's frame is not zeroed in production, so the per-port flag
bytes must be cleared by the code: kills the entry-loop mutants).

## 5. Outcomes not covered (7 of 134; no exclusion rows: 95 % without them)

Kept in the denominator. For the record, they are unreachable by the ROM's own code:

- 0x800A3AE8, 0x800A3B48, 0x800A3C4C, 0x800A3CD4, 0x800A40C0, 0x800A4104 fallthrough (lock-queue flag 0x8011194C
  still 0: create the queue). func_8008A704, called at 0x800A37E0 before the port loop, sets the flag to 1 when it
  is 0. Every store to 0x8011194C in the code images (scan for offset 0x194C under `lui 0x8011`: audio_queue_process
  0x8008A830, check_mpath_save 0x800A1430, track_process_main 0x800A2DAC / 0x800A2F5C / 0x800A30BC / 0x800A3258,
  track_collision_setup 0x800A2230, func_8008A704 0x8008A728, this function) sits in the same
  `if (flag == 0) { flag = 1; osCreateMesgQueue; osJamMesg; }` idiom and stores 1; nothing stores 0.
- 0x800A3F24 taken (+4 == 0 inside the other-port loop): the loop is entered only from 0x800A3D6C (just after
  `sb 1, 4(s4)`) or from 0x800A3D7C (after `lb 4(s4)` was nonzero), and nothing in between stores +4.

## 6. Mutation

`mutgate_w2.py ui --names track_render_process --per 40`: 30 counted, 28 killed, 10 identical-object equivalents.
- Reviewed equivalent (`tools/port/data/mutation/equivalent_manual.tsv`): `' < ' -> ' <= ' line 83`: the entry
  loop also clears `_fp+4`, a byte of the port's own shadow frame no code reads.
- Survivor: `' + ' -> ' - ' line 316`: the osRecvMesg message slot pointer `_fp+0x7C` -> `_fp-0x7C`. The slot is
  written only by the real osRecvMesg (stubbed by `os=1`) into the uncompared shadow stack; not claimed equivalent
  (in production it is a write below the frame), counted as a survivor.
(`--per 8`, the earlier lanes' setting: 5 / 5 killed.)

## 7. Gates

- `GC_BUILD_DIR=/tmp/cZ-build W2_EV_JOBS=8 bash gamecore/run_all.sh --only wave2/ui`: PASS (37 validated
  functions; evidence oracle 128 / 128 for this function).
- `make -s -C gamecore/ported regcheck GC_BUILD_DIR=/tmp/cZ-build`: 0 errors (`dispatch.tsv` unchanged).
- `GC_BUILD_DIR=/tmp/cZ-ship tools/gate/shipped.sh`: PASS (0 non-reviewed findings).
- `GC_BUILD_DIR=/tmp/cZ-pak tools/gate/pak.sh`: PASS (selftest, boot2, rumble, hotplug, ghost, create, images).
- `GC_BUILD_DIR=/tmp/cZ-play tools/playable/playthru_gate.sh`: 6 / 6 PASS.
- `tools/playable/run --modes`: PASS.
- `GC_BUILD_DIR=/tmp/cZ-norom tools/gate/no_rom.sh --strict`: PASS (51833 cartridge accesses, 0 ROM reads, 0 misses).
- Coverage: `reachmap.py evidence --build-dir /tmp/cZ-build --parts wave2/ui`, `lane_evidence.py`, `reachmap.py report`.
  `replaced.py` was not committed: in this worktree it rewrote the `via` caller names of 30 REPLACED rows
  (cosmetic, same classes); `replaced.tsv` is main's. `hwonly.py scan` not run (no new rows; a scan from a
  wave2/ui-only build dir would drop the other parts' rows, docs/125 sec. 3).

Worktree note: the pak captures `dumps/b15F/emu/*/cap/f800A377C_*` are gitignored; the lines read them through
`${ROOT}/dumps` (a symlink to the main checkout's `dumps/` here, not committed).

## 8. Files

New: `gamecore/wave2/ui/test/gen_cases_z.py`, `gamecore/wave2/ui/test/cases_gate_harvest_z.txt`, this doc.
Changed: `gamecore/wave2/ui/{overrides,gen}/track_render_process.c` (the word load, why (4) in the header),
`tools/port/data/mutation/{equivalent_manual.tsv,wave2-ui.json}`, `tools/coverage/data/{evidence.tsv,
evidence.meta.json,levels.tsv,gaps.tsv,reachmap.json,reachmap.md}`.
