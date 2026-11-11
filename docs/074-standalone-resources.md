# 074 — standalone: no ROM at run time, one resources folder (romfree)

Workstream "romfree" (owner decision docs/056 sec. 9, 2026-11-09: the decomp stands on its own;
at run time no ROM file and no RAM snapshots, only the compiled decomp + `Rush2049-Mac/Resources`).
Owned paths: `gamecore/core/`, `gamecore/ported/shims/`, `gamecore/boot/` (DMA / loader / kernel
files: `boot_res.c`, `boot_os.c`, `boot.h`, `test/lzss_check.c` unchanged), `tools/standalone/`
(new), `tools/playable/make_resources.py`, `Rush2049-Mac/Resources/data/` (generated), `tools/gate/no_rom.sh`
(new), `dumps/romfree/`, `docs/074-*`. Build dir `GC_BUILD_DIR=/tmp/romfree-build6`. No emulator
capture was needed. The snapshot-free lane ("snapfree", docs/075) is coordinated only through
this document (sec. 7).

## 0. Result

| | |
|---|---|
| cartridge reads | every one is served from a **named file** through the v2 manifest `Resources/data/MANIFEST.txt`; a read with no entry is a loud fatal naming the range; code ranges are refused by name ("code is not shipped") |
| inventory | sec. 1 + the generated table `docs/074-cartridge-inventory.md` (205 rows: every cartridge range, its purpose, the consumer seen in the runs, the file). Observed classes: power-on IPL3 copy, `inflate_rom 0x80006814` of the three code images, the loader 0x80097164 methods 0 / 1 / 2, MusyX sample streaming (15 584 PI DMAs into `res/009` in the gate's runs), `osPiReadIo` past the cartridge (open bus) |
| code images | not shipped. Boot segment, game image and both overlays are split into code (text / RSP ucode: 930 188 bytes dropped) and data (8 files, 140 KB: initialised data, rodata, tables, strings; the game image's 85 KB data block is `code/gamecode/data_8010FD80.bin`); data is loaded at its original address, code ranges are zeroed, bss is zeroed by the game's own code (sec. 3) |
| instruction-byte reads | static scan: 0 (`tools/standalone/scan_code_reads.py`, 1 823 files); dynamic code guard (mprotect of every code page of the mirror) over all 10 boot scripts: 0 reads. Three sites read bytes **inside code ranges** that are data the game treats as data; they are listed as findings (sec. 3.2): the two GSM tables are shipped as 8-byte sections, the exception preamble is synthesised by the host since batch 10 (no instruction word is shipped) |
| equivalence | `tools/standalone/equiv.sh`: the new loader leaves the RDRAM mirror **byte-identical outside the code ranges** to the pre-074 loader (whole code images + 1 MB boot.bin) at all 63 checkpoints of the 10 pad scripts |
| gate | `tools/gate/no_rom.sh`: sandboxed (ROM images, dumps, `Resources/start` unreadable), code guard on: **PASS** — boot gate no regression, 0 ROM-image opens / reads, 0 misses, 0 guard stops; app self-tests PASS with the ROM denied (sec. 6). *Batch-10 note:* the "BLOCKED with `Resources/start` hidden" state of this pass is stale: since docs/075 every self-test starts from the game's own boot (`Resources/start` no longer exists) and PASSES under `--strict` |
| boot gate | unchanged: title 439 frames / 0 own stubs; race / stunt / obstacle / battle 203 frames before the first own stub, SELECT TRACK (0x80) reached; attract 292 (start values recorded before any change, `dumps/romfree/modes_table_start.txt`) |
| tests | `gamecore/core/test.sh` 95 checks PASS (new: manifest, cartridge reads by name, loud misses, code guard read / store); `gamecore/ported/shims/test.sh` PASS (35 shims); `gamecore/boot/test.sh` PASS (oracle 72 functions, `lzss_check` 48/48 on the v2 folder, smoke); `tools/gate/app_selftest.sh`: every self-test PASS, `swift test` see sec. 7 |

## 1. Inventory of cartridge reads

### 1.1 Instrumentation

`RUSH_CARTLOG=<file>` (gamecore/core `gc_cart_log`) appends one TSV line per cartridge access:
`kind rom len dst served_by who`. Sources:

| point | kinds | who |
|---|---|---|
| `gamecore/boot/boot_res.c` (boot path: `tools/playable/run`, the app's `RUSH_BOOT=1`, `tools/gate/standalone.sh`) | `ipl3` (power-on), `inflate` (code-image data section), `res` (decoded resource via the inflate / LZSS endpoints), `pi` (PI DMA / `osPiReadIo` raw bytes) | N64 thread + running port |
| `gamecore/core/os_shim.c gc_pi_read` (the shim path: the app's start-image mode, tools) | `pi` | the caller's port (`gamecore/ported/shims/shims.c osPiStartDma` sets it) |
| `gc_rom_load` / any read served from a loaded ROM image | `ROM-OPEN`, `ROM-LOAD`, `ROM-IMAGE` | — |
| misses | `pi-MISSING`, `pi-CODE` | |
| code guard (sec. 5) | `CODE-GUARD` (a read of code: stop), `GUARD-RELEASE` (a store: memory reused) | |

A `# summary accesses=N rom_image_reads=M` line is written at exit.

### 1.2 Runs

| run | what it reaches | accesses |
|---|---|---|
| `tools/playable/run --modes` (10 scripts: title, title_menu, menu_audio / options / video, attract, race, stunt, obstacle, battle) | power-on, game image, front-end overlay, battle-HUD overlay (attract), strings, MusyX banks + menu song, fonts, front-end art, track icons, sample streaming | 10 450 in the gate run (10 155 of them sample streaming) |
| app self-tests (`physics walls interp framesync hleinterp audio`, start images: race track 2, stunt 1, battle 1, menu music) | MusyX sample streaming during races / menus (the start image holds everything else) | 5 429 PI DMAs in the gate run (3b), all `res/009` |
| `tools/playable/run --discover` (development, mipsi past stubs) | same set; code images come from the ROM file there (sec. 4.3) | dev only |

Venue loads (track / road / route / car / object resources) are not reached by any scripted run
yet (the scripts stop at SELECT TRACK; the race load starts behind the car-select screen). They go
through the same loader 0x80097164 by table id, which the closure (1.4) covers; the snapshot-free
lane's `tools/gate/standalone.sh` (docs/075) runs the game's own race load on this loader, so any
gap there is a loud fatal with the range.

### 1.3 Static census of the cartridge entry points

Every `jal` in the code of the four images (ROM disassembly) to a PI / decoder entry:

| call site (function) | target | what it reads |
|---|---|---|
| `0x80002124` boot_main | `osPiReadIo 0x800081D0` | 16 words at 0x00FFB000: past the 12 MB cartridge, open bus (no data; `boot_os.c t_pi_read_io`) |
| `0x80002334` main thread | `inflate_rom 0x80006814` | game image 0xB0CB10 -> 0x80086A50 |
| `0x800A1218` overlay loader `PrevMaxPath 0x800A11E4` | `inflate_decompress 0x800026C0` -> `inflate_rom` | overlay A *(0x8002B020) / B *(0x8002B024) -> 0x8038A400 |
| `0x8009720C` / `0x8009725C` / `0x80097294` loader `0x80097164` | `osPiStartDma` / `lzss_decompress 0x80002660` -> `lzss_decode 0x80004AFC` / `inflate_decompress` | resource id N by method 0 / 1 / 2 (ROM offset from the table 0x8011B5BC) |
| `0x8008AC54` `func_8008ABE4` (MusyX) | `osPiStartDma 0x80008630` | sample streaming inside the raw sample bank (id 9), KSEG1 or plain offsets |
| `0x80004AC8` / `0x80004B88` / `0x800067D4` / `0x800068AC` (inflate / LZSS window refills) | `osPiStartDma` | the compressed stream of the request above; behind the host endpoints `bsp_inflate_rom` / `bsp_lzss_decode` the decoded file is served (docs/072 sec. 1) |
| `0x800CBE50` `menu_back` | `inflate_entry_alt 0x8000697C` | **not a cartridge read**: inflates RDRAM -> RDRAM (input window 0x800354B0 = the source buffer) |

`osSpTaskLoad_full` / `__osInitialize_common` call SP / RSP register I/O (named `__osEPiRaw*` /
`__osSpRawReadIo` in the decomp symbol file), not the cartridge. No other code reaches the PI.

### 1.4 Closure

`tools/standalone/closure.py` (no ROM; reads only the shipped data sections): all 183 ids of the
loader's table (ROM offset 0x8011B5BC, method 0x80123564, decoded size 0x8002E580; 183 = the table
length, `tools/census/restable.py`) and the three code images (0xB0CB10, *(0x8002B020),
*(0x8002B024)) resolve to a manifest entry of the right kind and size; the only PI-addressable
(raw) range is `res/009_musyx_samples.bin` [0x039B40, 0x30C570).

The full per-range table is generated: `docs/074-cartridge-inventory.md`
(`tools/standalone/inventory.py MANIFEST OUT logs...`).

## 2. The resources folder (game data)

```
Rush2049-Mac/Resources/data/
  MANIFEST.txt                         v2 manifest (below)
  res/NNN_<label>.bin                  183 resources, as the loader leaves them in RDRAM
                                       (raw = cartridge bytes, lzss / deflate = decoded)
  code/boot/<name>_<vram>.bin          5 data sections of the boot segment (kind ipl3)
  code/gamecode/data_8010FD80.bin      game .data/.rodata (85 KB)
  code/ovl_a/data_803AF978.bin         front-end overlay .data/.rodata
  code/ovl_b/data_80393B34.bin         battle-HUD overlay .data/.rodata
```
191 files, 20.3 MB. Labels are `tools/census/labels.py` (e.g. `res/009_musyx_samples.bin`,
`res/150_road_DM6.bin`). Written by the development-only extractor:

```
python3 tools/standalone/extract.py Rush2049-Mac/Resources [--rom ROM]   # ROM: --rom, $GC_ROM, else the repo's .z64
```
It removes everything a previous extractor wrote (incl. the pre-074 `boot.bin`, `code_XXXXXX.bin`,
`NNN.bin`) and asserts the section maps against the image sizes and the decomp's overlay
`text_end`. `tools/playable/make_resources.py DIR` is now a wrapper for it (the scripts that call it
keep working).

### 2.1 MANIFEST.txt v2

First line `# rush2049-resources v2 ...`; `#` lines are comments; one TSV line per entry:

| column | meaning |
|---|---|
| file | path under `data/`; `-` = not shipped (code, bss, headers) |
| id | resource id, `-` = none |
| rom | cartridge offset: the lookup key of a request (resource / image), or the linear cartridge address (raw, boot segment and its sections) |
| kind | `raw` resource (cartridge bytes [rom, rom+size) = file; PI DMA served from it) / `lzss`, `deflate` resource (decoded; served by the loader endpoints by rom) / `segment` the linear boot segment / `image` a DEFLATE code image (inflate_rom) / sections: `ipl3` (data of the boot segment: file at vram, and cartridge bytes [rom, rom+size)), `data` (data of an image: file at vram), `text`, `ucode` (code: not shipped), `bss` (zeroed by game code) |
| size | bytes (file / range) |
| sha1 | of the file (`-` for unshipped) |
| vram | RDRAM address (segment / image / sections) |
| image | owning segment / image (`boot`, `gamecode`, `ovl_a`, `ovl_b`) |
| note | purpose, provenance |
| consumed | cartridge bytes the ROM's decoder reads (lzss / deflate / image), `-` |

Lookups (gamecore/core `gc_res_*`): a request by ROM key (`gc_res_find`), a raw cartridge range
(`gc_res_cart_read`: the linear entries; `-3` if it is code, `-1` if nothing covers it). The first
five columns keep the layout the app bridge parses (`gcb_resources_init` maps `raw` / `ipl3`
lines as PI regions); `consumed` stays last because `tools/playable/run` / `tools/gate/*.sh` test
for a header ending in `consumed` (pre-074 folders also pass that test: sec. 7).

Nothing ROM-derived is compiled into gamecore: the code knows only the folder layout and the game
addresses it already used (the resource tables are read from the mirror / the manifest).

## 3. Code images: code vs data

### 3.1 Section maps (`tools/standalone/extract.py`, with sources)

| image | code (not shipped) | data (shipped, at vram) | bss (zeroed by) |
|---|---|---|---|
| boot segment, cartridge 0x1000 -> 0x80000400 (IPL3) | 0x80000400..0x800277D0 libultra / libc / scheduler / decoders / MusyX boot tail (splat.us.yaml: code to ROM 0x283D0); 0x800277D0..0x80027DD0 the GSM asm islands (disassembly); RSP microcode 0x80027DD0..0x8002AF80 (rspboot, an unreferenced RSP text, F3DEX2 text, audio ucode text) and 0x8002DDF0..0x8002E440 (F3DEX2 / audio DMEM images) — the RSP stage is high level on the host | 0x8002AF80..0x8002DDF0 `boot_data_1` (overlay ROM pointers, deflate tables, libc strings), 0x8002E440..0x8002E8E0 `boot_data_2` (build stamp, default DLs, resource size table 0x8002E580, language byte 0x8002E860), + the two 8-byte sections of 3.2 (the 16-byte exception preamble is code, synthesised by the host, docs/077 sec. 5) | 0x8002E8E0..0x80086A50 by the entry 0x80000400 |
| game image 0xB0CB10 -> 0x80086A50 | 0x80086A50..0x8010FD80 (main 0x80002238 invalidates the I-cache over exactly this; incl. 10 small opaque code runs of the conveyor; 0x8010FD7C..80 is zero padding, asserted) | 0x8010FD80..0x801249F0 (main invalidates the D-cache over it): the 85 KB block, resource tables, strings, jump tables | 0x801249F0..0x8017A640 by main (bzero after inflate_rom) |
| overlay A *(0x8002B020) = 0xB5C534 -> 0x8038A400 | ..0x803AF978 (extents.json `text_end`) | 0x803AF978..0x803B9A50 | ..0x803BAE20 by the overlay loader 0x800A11E4 (its arguments) |
| overlay B *(0x8002B024) = 0xB6FEC4 -> 0x8038A400 | ..0x80393B34 | 0x80393B34..0x80394F70 | ..0x8039B440 by 0x800A11E4 |

Loader behaviour (`boot_res.c`): power-on zeroes the mirror and loads the boot `ipl3` sections;
`inflate_rom` of an image zeroes its code ranges at the destination, loads its data sections and
returns the full decoded size (the ROM's return value and the side effects in `bsp_inflate_rom` are
unchanged). The rest of the IPL3's 1 MB copy (cartridge 0x2F4E0..0x101000 landing at
0x8002E8E0..0x80100400) is not modelled: the entry zeroes 0x8002E8E0..0x80086A50 and the game
image covers 0x80086A50..0x801249F0 before any game code runs (the equivalence of sec. 5 shows
the result).

### 3.2 Findings: game C that reads bytes inside a code range

The scan and the guard found exactly three sites, all data the game itself treats as data; each is
shipped as its own small section (kind `ipl3`) instead of being a bug in the port:

| site | bytes | why it is data | shipped as |
|---|---|---|---|
| `osInitialize 0x80007E80` (`boot_os.c t_os_initialize`) copies 16 bytes from 0x8000C980 to the exception vectors 0x80000000/80/100/180 | `__osExceptionPreamble`: `lui k0,0x8001; addiu k0,k0,-0x3670; jr k0; nop` | libultra copies these instruction words as data; nothing on the host executes or reads the vectors afterwards batch 10: **not shipped** — manifest kind `text`; `boot_os.c t_os_initialize` writes the four words itself (a jump through k0 to the handler 0x8000C990), docs/077 sec. 5 |
| `func_800277D0` (GSM asm island; `gamecore/wave2/musyx/overrides/func_800277D0.c`) reads `0x800278BC + xmaxc` | 8 x s8 exponent / mantissa table inside the island | the asm locates it PC-relatively (`bltzal`); index 0..7 | `code/boot/gsm_exp_table_800278BC.bin` |
| `func_800278C4` (`overrides/func_800278C4.c`) reads `0x80027978 + 2 bc` | 4 x u16 QLB table after the island | bc is a 2-bit GSM field (0..3); the port's note on bc > 3 reading the following code would read zeros now (unreachable from a GSM bitstream) | `code/boot/gsm_qlb_table_80027978.bin` |

`gamecore/render rdl_scan_objects` scans the whole mirror for OBHD records (host renderer
heuristic); over the code ranges it now sees zeros instead of instructions — no record can start
there, so its result is unchanged (the scan is a host search, not a game read).

## 4. ROM-offset reads replaced

### 4.1 gamecore/core

* `core.c` sec. 7: the manifest (`gc_res_open/find/find_name/read/cart_read`), the access log, the
  ROM-image read counter (`gc_rom_image_reads`; `gc_rom_data` / `gc_rom_r*` count), the code guard.
  The mirror is an anonymous page-aligned mapping (needed by the guard; tools that point
  `gc_rdram` at their own buffer keep working, only our mapping is unmapped).
* `os_shim.c gc_pi_read` (every host-layer cartridge read): (a) files mapped by `gc_pi_map_file`,
  (b) the manifest by name (opened by `gc_res_open`, else `$RUSH_RESOURCES`, else the folder of the
  first mapped file — the app's `gcb_resources_init` maps `<dir>/data/...`), (c) a ROM image **only
  if a development tool called `gc_rom_load`** (oracles, tools/audio/native), counted and logged
  `ROM-IMAGE`; a code range is refused by name; anything else returns -1 and the callers abort
  naming the range. The app never calls `gc_rom_load`.

### 4.2 gamecore/boot (`boot_res.c`, `boot_os.c`, `boot.h`)

`boot_res.c` resolves everything through the manifest: power-on (`ipl3` sections; no `boot.bin`),
`boot_res_load_code` (image data sections, code zeroed, returns the image size),
`boot_res_load_by_rom` (decoded resource by ROM key), `boot_res_consumed` (manifest column),
`boot_res_pi_read` (linear entries; `-3` code / `-1` missing). `boot_os.c`: the PI DMA and
`osPiReadIo` fatals name the range and say whether it is code or missing; `boot_run` sets the
thread-name hook for the log. API names of `boot.h` are unchanged (snapfree's `standalone.c` and
the app use them).

### 4.3 Development interpreter builds

Builds that link mipsi (`tools/playable/run --discover`, `tools/gate/standalone.sh --discover`,
`gamecore/boot/test.sh`'s `lzss_check`) execute unported ROM code from the mirror and therefore need
the code bytes. `boot_res_open` detects them (`dlsym(RTLD_DEFAULT, "mipsi_call")`; static
executables export their globals) and only there loads the IPL3 copy and the code images from the
ROM file ($GC_ROM / default), every such read logged `ROM-IMAGE`. Production builds (the app, the
playable runner) do not link mipsi; the gate asserts zero `ROM-*` lines.

### 4.4 gamecore/ported/shims

`shims.c osPiStartDma`: names the caller for the log; the fatal names the cartridge range and
docs/074. `shim_oracle.c` keeps its ROM image (it is the ROM-vs-C oracle).

## 5. Evidence

* **Equivalence** (`tools/standalone/equiv.sh`, development: needs the ROM and git, reads the
  pre-074 `boot_res.c` / `boot_os.c` / `make_resources.py` with `git show HEAD:`): both loaders run
  every pad script with `tools/standalone/equiv.c` and dump the mirror every 300 fields; outside
  the code ranges (boot + game image always, an overlay while its loaded flag 0x8011ED00 / 04 is
  set) the dumps are byte-identical: **63 / 63 checkpoints, 10 scripts** (attract: overlay A
  freed, overlay B loaded at field 900; identical). So no game code, on these paths, observes a
  code byte, the IPL3 tail, or anything the old loader wrote and the new one does not.
* **Code guard** (`RUSH_GUARD_CODE=1`): every whole 16 KB page inside a code range of a loaded
  image is `PROT_NONE` (802 816 of 930 188 code bytes; the 127 372 bytes in partial pages — page
  edges and the RSP microcode between data sections — are covered by the equivalence instead).
  A load stops the process with the N64 address, the thread + port and a backtrace; a **store**
  releases the span (on the N64 nothing stores into resident code, so the memory has been reused).
  Over the 10 scripts: 0 loads; 1 release: attract, `func_80095EC0` (the heap free's 0x7FFF0BAD
  fill) when the game frees overlay A's block (`0x800CA3B4` display_enable path).
* **Static scan** (`tools/standalone/scan_code_reads.py`): 0 reads of a constant inside a code
  range in 1 823 sources (gamecore incl. unvalidated ports, the app bridge); with the three 3.2
  sections re-marked as code it reports exactly those three sites (the negative control).
* **Closure** (1.4), **tests** (sec. 0).

## 6. Gate `tools/gate/no_rom.sh`

```
GC_BUILD_DIR=/tmp/<key>-build6 tools/gate/no_rom.sh [--strict] [--no-app]
```
Runs inside `sandbox-exec` with file reads DENIED for `*.z64 / *.n64 / *.v64 / *.u27` anywhere,
`dumps/`, `sf2049-*`, `dc-versions/`, `harness/`, `/tmp/m64ctl` and `Rush2049-Mac/Resources/start`
(nothing is renamed: parallel lanes are not disturbed), with the access log and the code guard on:

0. sandbox canary (the ROM and a snapshot are unreadable inside); the folder is v2, every shipped
   file matches its sha1, no code shipped, no pre-074 file;
1. static scan; loader closure (sandboxed);
2. `tools/playable/run --resources Rush2049-Mac/Resources --modes` against
   `dumps/romfree/modes_table_start.txt` (title 0 own stubs and frames >= start; every mode frames
   before the first own stub >= start; race / stunt / battle reach SELECT TRACK);
3. app self-tests with `Resources/start` hidden: PASS, or BLOCKED when a start snapshot is needed
   (`--strict`: BLOCKED fails; since docs/075 no self-test needs one, so step 3 PASSES); 3b: the same with the snapshots readable (ROM still denied) must PASS;
4. the access logs: zero `ROM-OPEN` / `ROM-LOAD` / `ROM-IMAGE`, zero `pi-MISSING` / `pi-CODE`, zero
   `CODE-GUARD`, every summary `rom_image_reads=0`.

Result (this tree, archived `dumps/romfree/no_rom_gate.txt`): **PASS**. Steps 0-2 PASS (boot table
`dumps/romfree/modes_table_no_rom.txt` = the start table); 3: all six self-tests BLOCKED (start
snapshots); 3b: all six PASS; 4: 15 879 accesses, all by named files, 0 ROM-image opens / reads,
0 misses, 0 guard stops (1 guard release, attract, sec. 5). *Batch 10 (docs/077 sec. 7): step 3 is no
longer BLOCKED — every self-test PASSES with `Resources/start` hidden (it does not exist since
docs/075); the current gate result is in docs/077.*

## 7. Coordination (snapfree and other lanes)

* **snapfree (docs/075)** *(stale since batch 9: the self-tests start from the game's own boot and PASS with `Resources/start` hidden; kept for history)*: with `Resources/start` hidden every app self-test is BLOCKED: they all
  start from `start/snap_*.gz` (physics / walls / interp / framesync / hleinterp: venue images;
  audio: `snap_menu_music.gz`). `Resources/frontend/fe_globals.bin` / `fe_module_state.bin` are
  front-end RAM slices too (RushFrontend), not cartridge data. `tools/gate/standalone.sh` boots on
  this loader: a race load it reaches that needs an unlisted range dies loudly naming it — please
  report such a range here; the manifest has every table id, so none is expected.
* **Stale folders**: `tools/playable/run`, `tools/gate/app_selftest.sh`, `tools/gate/standalone.sh`
  and `gamecore/boot/test.sh` regenerate the folder only when the manifest header does not end in
  `consumed`; a pre-074 folder passes that test and now stops with "not a v2 resources manifest:
  rerun tools/standalone/extract.py". Fix once with `rm -rf $GC_BUILD_DIR/resources` (or run the
  extractor). Owners of those scripts: test `head -1 MANIFEST.txt | grep -q 'rush2049-resources v2'`.
* **App lane**: `gcb_resources_init` could call `gc_res_open(dir)` explicitly (today core infers the
  folder from the first mapped path). `Tests/GameCoreTests.testAudioDrivenPerTick` expects
  `gcb_resources_init >= 2` ("boot.bin + sample bank"): it now maps the sample bank + the 5 boot
  `ipl3` sections (6), so it passes, but its message should drop "boot.bin".
* **Docs to refresh by their owners**: docs/072 sec. 1 "Resources" table and
  `Rush2049-Mac/Resources/README.md` (row `data/`) still describe `boot.bin` / `code_XXXXXX.bin` /
  `NNN.bin`; the layout is sec. 2 here.
* **Owner**: `Rush2049-Mac/.gitignore` still ignores `Resources/data/`. The folder now holds no code
  (only data sections and resources; sec. 3), so it can be un-ignored and committed as decided.

## 8. Remaining

* Venue loads are covered by the closure, not by a scripted run (no boot script reaches the race
  load yet; snapfree's standalone runner will).
* The code guard sees 16 KB pages; partial-page code bytes (127 KB) rely on the equivalence check.
* `tools/playable/run --discover` and other interpreter tools still need the ROM (by design: they
  run ROM code).
