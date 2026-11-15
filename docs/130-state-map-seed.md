# 130. State map seed, address inventory and progress report (phase 0, lane B)

Status: **done for phase 0** (docs/121 sec. 5): the RDRAM access inventory, the seed `tools/refactor/state_map.tsv`
and the progress report. Tooling and data only. Nothing under `gamecore/` changed. The function-name list (item 4 of
the lane brief) moved to a separate lane before any of it was written, so this lane has no partial name file.

## 1. What was built

All in `tools/refactor/` (Python 3, Homebrew LLVM's libclang through its own `clang.cindex` bindings, so nothing is
installed):

| file | what it does |
|---|---|
| `rtree.py` | shared helpers: the production file set of a tree (`gamecore/` or later `game/`), the subsystem of a file, loading libclang |
| `scan.py` | parses every production C file with libclang and writes one row per RDRAM access site (sec. 2) |
| `defines.py` | every integer `#define` in the tree, with its line comment (libclang preprocessing record) |
| `statemap.py` | builds the inventory, the pointer-field and conflict lists, the seed state map and a summary (sec. 3) |
| `progress.py` | per-subsystem progress report for a tree (sec. 5) |
| `check.py` | self-check: scans three reference files and checks the scanner against accesses described in docs/043/066 |
| `data/arrays.tsv` | curated: 14 arrays of records whose base, stride and role our code or docs already establish |
| `data/rushtherock_names.tsv` | curated: 10 arcade names (names only) with the evidence that the N64 field does the same thing |

Generated (committed so later lanes can diff against them; regenerate with the commands in sec. 6):
`state_map.tsv`, `data/address_inventory.tsv`, `data/pointer_fields.tsv`, `data/conflicts.tsv`,
`data/inventory_summary.json`. They come only from our own C and docs, plus names from the decomp repo and
rushtherock. None of it is ROM-derived.

### 1.1 Which code is scanned

"Production" means what `libgamecore.a` + `libgamecore_ported.a` compile (docs/071, docs/126 sec. 1.1):
`gamecore/<sub>/*.c` without tests or `main()` files, the merged registry's port sources (`tools/port/merge.py`
manifest: one source per ROM address, so the non-production `gen/` copy of an overridden function is not counted),
the runtime/shim/hand-adapter sources, and the `HAND_SRCS` of `ported/hand/*_adapters.mk`. Files `#include`d by a
production file (the battle sources in `battle_adapters.c`) are scanned through it. In total that is 1,688 translation
units. `--set all` scans every non-test `.c` instead.

## 2. The scanner (`scan.py`)

Every call is found on the AST after macro expansion, so local macros such as `LDF`, `CV`, `RS16` are seen
through. Accessors recognised: `pp_ld_*`/`pp_st_*` (pp_rt.h), core's `gc_r*`/`gc_w*`/`gc_read`/`gc_write`, the
battle code's `BU8 ... WF32` (bx_mem.h), and `gc_be*` on `gc_rdram`. Each site also records:
- **ref**: an RDRAM constant or array element passed as an argument (`pp_ai(0x80146138)`, memcpy-likes). The
  address escapes to the callee, width unknown.
- **arg**: every call-site argument that resolves to an address, for parameter resolution. Both direct C calls and
  `pp_call` registry calls are covered; for a registry call the callee is found by ROM address.
- **regcall**: every `pp_call*` site.
- **sig**: each function definition with its parameter names and ROM address. The ROM address comes from the
  `func_XXXXXXXX` name, the registry name in `tools/coverage/data/levels.tsv`, or the `/* 0x... */` /
  `@ 0x...` comment just above the definition.
- `written`: the identifier the source spells at the call (the accessor, a local macro, or later a typed `LD`/`ST`).

The address argument is evaluated symbolically to `C + sum(k_i * t_i)`. Literals are folded with libclang's own
constant evaluator, so macro constants resolve. The evaluator handles `+ - * << & |`, casts, parentheses, GNU
statement expressions, `?:` with equal arms, and inline helpers with a single `return` (`race_car(i)`,
`race_rec(s)`). Locals are handled this way:
- A local the function never reassigns is replaced by its initializer.
- A walking pointer (`u32 rec = 0x80152818; ... rec += 0x3B8`) becomes `C + 0x3B8*idx`.
- A pointer loaded from memory becomes a `*[X]` term.
- `pp_sp` and `PP_FRAME` variables mark the shadow stack.

Classes:

| class | meaning |
|---|---|
| abs | a constant RDRAM address |
| indexed | constant + index terms: an array. Any term scaled by a stride counts as an index, including loaded slot numbers. A coefficient-1 term counts as an index only when the constant is itself an RDRAM address (byte tables). |
| ptr | parameter or local pointer + offset (heap objects, struct pointers). The port generator's `K /*Struct.field*/` comments are kept as hints. |
| ptrglob | a pointer loaded from a known or computed address, plus an offset |
| stack | the shadow stack |
| opaque | anything non-linear |

`statemap.py` then resolves **parameters** across calls. It iterates to a fixed point, so a car pointer passed down
two levels also resolves. When every call site of a function passes a known address or array element for a pointer
parameter, the parameter's accesses take those addresses.

### 2.1 What share is resolved (reference, production set)

| | sites | share |
|---|---:|---:|
| load/store sites | 56,373 | 100 % |
| resolved to a constant address or array element (abs 13,272 + indexed 11,452 + via parameters 803) | 25,527 | 45.3 % |
| shadow stack (`pp_sp` frames: locals, not game state) | 6,014 | 10.7 % |
| **unresolved** | 24,832 | 44.0 % |
| of which pointer + offset, from a parameter or local the callers do not pin down | 15,622 | |
| of which pointer loaded from memory (`*[X]+off`; 2,291 from a constant X such as the display-list pointer 0x80149438 or the string table 0x8017A4E4) | 7,184 | |
| of which non-linear (`opaque`) | 2,026 | |

There are 2,344 distinct constant addresses. Of the unresolved pointer sites, 6,989 carry a decomp struct comment,
which tells their record type even though the address is unknown. Those are listed in `data/pointer_fields.tsv` by
struct, and the pointer-loaded ones by source pointer. Phase 2 has to type them at their allocation sites (docs/121
sec. 5: heap and stack data "get types at their allocation sites"). The unresolved share is mostly heap objects,
linked lists, inflate/zlib state, the audio library's structures, display lists and track data loaded at run time.
A static scan cannot place those, and this map does not guess them.

## 3. Inventory and state map (`statemap.py`)

**Arrays.** Indexed accesses are grouped by their primary stride. The base is the curated array when the stride
matches and the address falls inside it. Otherwise it is the RDRAM literal the code wrote (the anchor). Anchors of one
stride less than one stride apart are merged into one array. Inner strides (`game_car[i].pos[j]`) are kept as a
second index.

**Folding.** A constant-address access that lands on a known field of an array is folded into that field and
recorded as "absolute accesses to element k". For a curated array this applies within its count; for any other
array it needs a matching field offset and k < 8. 473 accesses were folded.

Result: 5,171 fields (2,741 scalars, the rest fields of 757 arrays), each with every function that touches it.

### 3.1 Names and confidence

Names are taken in this order (docs/121 sec. 2.5). A lower source still appears in the evidence column when a higher
one won.

| source | how it is used | confidence |
|---|---|---|
| rushtherock (`data/rushtherock_names.tsv`) | 10 entries, 18 fields once vectors are expanded: `cars[i].V/W/RWV/RWR/UV/slot/laps`, `game_car[i].place/place_locked/distance`. Each row cites the doc or code that shows the N64 field does what the arcade field does. The tool checks the type against the inventory and lowers the confidence on a mismatch. | high (laps: medium, because the arcade field lives in CAR_DATA and the N64 one in the car struct) |
| our `#define`s | an address define equal to a scalar's address, or an offset define whose name appears at the access site and whose value equals the field offset (the arithmetic is proven, not guessed). Shared header names with a comment win over file-local short names (`CNT`, `PTR`). | high if the define is in a header, or has a comment and a name of 5+ characters; else medium |
| curated array names (`data/arrays.tsv`) | `cars`, `game_car`, `players`, `pads`, `paks`, `views`, `models`, `stunt_tricks`, `stunt_scores`, `checkpoints`, `slots`, `unlocks`, `object_models`, `routes` | (array level) |
| decomp struct comments | the port generator's `K /*Struct.field*/`, used only when K equals the field offset (or K + n*size inside a field, giving `field[n]`). Placeholder names (`unk`, `byteN`, `valueN`, `fXXX` ...) are ignored. | medium only when two or more independent decomp struct drafts agree at that exact offset; else low |
| decomp globals (`include/game_globals.h`, `symbol_addrs.us.txt`, non-`D_` data symbols) | exact address match | low |
| none | `unk_<addr or offset>` | blank |

Counts: 218 high (201 from our defines, 17 from rushtherock), 163 medium, 817 low, 3,973 unnamed. The low
decomp names are kept so phase-2 lanes can see the candidate. They should not be taken as names without checking:
- The decomp names 0x80152918 `gTirePositionWorld`, but that address is `game_car[0].distance`, the race-ranking
  key.
- The per-file decomp drafts name `cars[i]+0x3D4` `Model.crashflag` while the code reads it as f32.
- Names like `velocity_a..h` are placeholders.

The **struct path** is `<array>[i].<field>` (plus `[j]` for an inner stride) for array fields, and the name for
scalars. A scalar name that two addresses would share gets the address appended and is flagged.

### 3.2 Conflicts (`data/conflicts.tsv`)

- **width** (122): one address read with two widths, or as float and int. Most are words copied as u32 that are
  otherwise f32 (memcpy-style copies, e.g. 0x8002AFB4); a few are real unions (0x8011028C s32/s8,
  `game_car[i]+0x1C` f32/s16). Phase 2 must decide each one as a C union or a copy helper.
- **overlap** (182): a field starting inside the previous one. These are byte views of words, 2-D records, or a
  misplaced array base.
- **name** (79): one address with several names in our own code. Examples: 0x8002EB90 is `RACE_G_CLOCK`,
  `UNL_TIMER_SEC`, `DM_TIME_NOW` and `osScElapsedTime`; 0x80150B70 is views, markers and cameras. **dup-name** (13):
  one name for several addresses (file-local `CONF`, `CURSOR`, `DONE`).
- **overlay range**: 1,401 fields lie in 0x8038A400..0x803BB380, which overlay image A (front end) and image B (battle
  HUD) both use for different data. They are flagged in the map. Phase 2 needs a per-image struct (a union of the
  two overlays' data).

## 4. Confidence, in one line each

- **high**: either our code names the address with a header or commented `#define` (and, for offsets, the name is
  at the access site with matching arithmetic), or a rushtherock name whose role our docs prove, with a matching type.
- **medium**: our define is weaker (file-local, uncommented), or the decomp drafts agree with each other.
- **low**: a single decomp guess. A candidate, not a name.
- **blank**: unnamed on purpose.

## 5. Progress report (`progress.py`)

Per subsystem it reports the following columns:
- `access`: load/store sites.
- `raw`: sites not written through a typed field accessor. `--typed`, default `LD,ST,LDP,STP`, the phase-2 macros
  of docs/121; the phase-2 exit criterion is raw = 0.
- `mapped`: sites whose address is a named state-map field (state-map coverage).
- `unres`: sites the scan cannot place.
- `stack`: shadow-stack sites.
- `regcall`: `pp_call*` sites left.
- `func_`: function definitions still named `func_XXXXXXXX`, counted once per ROM address.

`--tree game` works as soon as `game/` exists. For now the production list still comes from `tools/port/merge.py`,
re-rooted onto the tree.

Baseline, the reference `gamecore/` (production set):

```
subsystem                access      raw   mapped   map%    unres    stack  regcall    func_    fns
ai                          296      296       27   9.1%       86       34       13        0     10
audio                        37       37       10  27.0%        9        6        7        0     65
battle                     2133     2133      444  20.8%     1100        0        2        0    155
boot                       2567     2567      630  24.5%      769      361      657        0    500
core                          7        7        0   0.0%        7        0        0        0    106
crash                       292      292       97  33.2%      109       27       12        0      9
debugmenu                    87       87       65  74.7%        6        0        0        0     22
frontend                   6681     6681     1456  21.8%     1883      988     1727        0    652
hud                          74       74       38  51.4%       22        0        0        0      6
input                       209      209      133  63.6%        0        0        0        0     13
modes                       187      187       89  47.6%       59        0        0        0     17
objects                     416      416       30   7.2%      376        0        0        0     27
physics                     663      663       36   5.4%      407      172       58        0     63
ported/ai                   491      491       85  17.3%      367       17       86       15     35
ported/audio               1641     1641      320  19.5%      950       53      201       67    176
ported/battle                56       56       23  41.1%       17       13       10        1      7
ported/boot_sched            40       40        2   5.0%       26        0        4        2      6
ported/camera              1344     1344      114   8.5%      798      199       69       16     63
ported/effects              122      122       52  42.6%       41        6       18        3     15
ported/frontend            1054     1054      117  11.1%      660      100      176       44    110
ported/game_loop            564      564      124  22.0%      176       17       92        5     99
ported/hand                  11       11        2  18.2%        9        0        6        0    199
ported/hud                  322      322       71  22.0%      145       27       21        5     14
ported/inflate              604      604        8   1.3%      561       12        0       11     13
ported/input                341      341      177  51.9%      126        0       24        9     35
ported/math                 230      230       13   5.7%      132       74       11        2     12
ported/memory_res           288      288       99  34.4%      175        0       26       10     27
ported/modes               1995     1995     1088  54.5%      220      245       50       23     38
ported/multiplayer          337      337       64  19.0%       86       30        4        4      9
ported/objects             1473     1473      384  26.1%      838      129       63       18     75
ported/physics             2942     2942      403  13.7%     2164       98      167       65    132
ported/race                1923     1923      253  13.2%     1370      174       58       31     75
ported/render              1528     1528      249  16.3%      899      272       98       16     63
ported/rt                     2        2        2 100.0%        0        0        0        0     27
ported/shims                401      401       85  21.2%      230       48       36        0     98
ported/track               3189     3189      130   4.1%     2107      804       69       19     52
ported/unknown             4145     4145      646  15.6%     2024      634      251      330    355
race                       1769     1769      845  47.8%      415      167      188        0    127
render                       46       46       23  50.0%        6       15       20        0    118
unlocks                     272      272       77  28.3%       43        0        0        0     25
wave2/loop                 2779     2779     1081  38.9%      624      144      526       47    132
wave2/musyx                5787     5787     1248  21.6%     2758      268      973      384    473
wave2/ui                   2775     2775      851  30.7%      862      341      649       19     87
wave2/vehicle              2739     2739      824  30.1%      766      415      490       15     90
wave2/world                1514     1514      621  41.0%      404      124      487       24     89
TOTAL                     56373    56373    13136  23.3%    24832     6014     7349     1070   4521
```

Every access is raw in the reference, as expected. `mapped` counts a field with a name of any confidence (high
through low). 1,070 production function definitions are still `func_` (by ROM address; the registry-level count in
docs/121 is 1,134 across all tracked functions, including dead ones). There are 7,349 registry call sites.
docs/121's "about 3,500" counted call sites by a different pattern; this is the parser's count of `pp_call*`
expressions in production code.

## 6. How to run

```
python3 tools/refactor/check.py                         # self-check (about 2 s)
python3 tools/refactor/statemap.py                      # scan + defines + inventory + state map (about 25 s)
python3 tools/refactor/statemap.py --accesses A.tsv --defines D.tsv   # rebuild from saved scans (<1 s)
python3 tools/refactor/scan.py --out A.tsv [--tree game] [--set all] [--files f.c ...]
python3 tools/refactor/progress.py [--tree game] [--accesses A.tsv] [--json out.json]
```

`SFRUSH_DECOMP` points at the decomp checkout. It defaults to the nearest `SFRush2049-decomp` in the repo or a
parent directory, so a worktree under `.claude/worktrees/` finds the main checkout's. The curated inputs are the two `data/*.tsv` files above;
everything else is regenerated. The self-check passes (9 expectations: constant addresses, inline helpers, a walking
pointer, a macro-named offset, a decomp struct comment with its offset, the shadow stack).

## 7. Limits

- **Static only.** Heap, list and pointer-carried accesses (44 % of sites) are inventoried with their offsets and
  type hints but not placed. The runtime complement would be the G-ram per-frame RDRAM diff (docs/121 sec. 4) with an
  access trace: record the address and width per access site during the playthrough scripts. That would place most of
  them and check the static map. It is not built here.
- **Parameter resolution is all-or-nothing per parameter.** One unresolvable caller keeps the parameter unresolved.
  When the callers pass different arrays, the access is recorded at each of them.
- **Array bases** come from the curated list or the literal the code wrote. An uncurated array whose code always
  writes base+offset gets its base wrong by that offset (watch the `overlap` conflicts). Counts are known only for
  curated arrays.
- **Overlay data** shares addresses between image A and image B. The map flags those fields but does not split them
  per image.
- **Names**: 3,973 fields stay unnamed on purpose. The rushtherock set is small because each entry needs a doc that
  shows the same role. Candidates for the next pass are the remaining MODELDAT/CAR_DATA fields our docs already
  describe (rpm, gear, crash state, mph).
- `func_` counts definitions in production code. Dead functions without a production definition are not counted.
