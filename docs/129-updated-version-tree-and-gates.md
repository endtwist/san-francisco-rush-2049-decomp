# 129 — updated version, phase 0 lane A: the game/ tree, the tree switch, G-obj and G-ram

Scope: docs/121 sec. 3, 4 and 5 (phase 0): create `game/`, teach every build path to target either tree with one
switch, and build the two refactor gates G-obj (identical object code) and G-ram (identical RDRAM every field),
wired into one `tools/refactor/gate.sh`. Tooling only: nothing under `gamecore/` changed, and no game code in
`game/` changed (every C and header file of `game/` is byte-identical to `gamecore/` at `reference-v1`).

## 1. Result

| | |
|---|---|
| `game/` | copy of `gamecore/` at tag `reference-v1` (2574 tracked files); C/H byte-identical; only its scripts changed (sec. 2) |
| tree switch | `GC_TREE=gamecore` (default) \| `game` \| a path, read by `tools/refactor/tree.sh` and the Python tools; `game/` scripts point at their own tree by themselves |
| `game/run_all.sh -j 5` | **21 pass, 0 fail, 2 skip** in 558 s wall (gamecore in the same worktree: 21 / 0 / 2) (gamecore: 21 pass, 0 fail, 2 skip in the same worktree) |
| leak check | every compile of that run logged by a `cc` wrapper (ccache behind it): 4238 compiles, **none** names a `gamecore/` source or include dir; the merged registry manifest lists 1525 `game/` sources and no `gamecore/` one; the build dir records `game` |
| playthrough / modes / pak gates, runner from `game/` | runner built from `game/` (`GC_TREE=game`): playthrough gate **PASS** (6/6, 0 stubs), `run --modes` **PASS** (11 modes, 0 stubs), `tools/gate/pak.sh` **PASS** (selftest 59/59 + 5 sessions + images); Mac app `GC_TREE=game swift build` links `.gamecore-game` (built side by side with `.gamecore`) |
| G-obj | `tools/refactor/gobj.py`: gamecore vs game, all 1690 production units (ported 1615, lib 130, runner 24; 1769 compile pairs): **identical** in 62 s; selftest: identity PASS, cosmetic edit PASS, constant edit FAIL naming `_in_pad_read` |
| G-ram determinism | game/ against itself, all 22 sessions: **identical every field** (140876 fields); no non-determinism found |
| G-ram gamecore vs game | **22 / 22 sessions identical every field** (140876 fields: 11 modes, 6 playthrough, 5 pak), 164 s wall at -j 5 incl. 87 s for building both runners |
| G-ram selftest | identical copy PASS; frame-counter mutation caught at field 1000, 1 byte at 0x80142AFF (base 0xF5 / head 0xF6) |
| `tools/refactor/gate.sh` | **PASS** (phase 0 has no `game/` at the merge base, so G-obj ran gamecore vs game on all 1769 compile pairs: 46 s; G-ram 164 s): about 3.5 minutes |

## 2. The game/ tree and the tree switch

**Copy.** `git archive reference-v1 gamecore` unpacked as `game/` (first commit of the lane, unchanged bytes).
Gitignored data (fixtures, RDRAM excerpts, captures) is never committed, so `game/` gets none from git:
`tools/refactor/link_game_data.sh` links every untracked, ignored data file of `gamecore/` to the same path under
`game/` as a relative symlink (259 in a worktree whose gamecore data is linked from the main checkout; idempotent;
the links are gitignored by the new `game/**` rules in `.gitignore`). **Run it once in the main checkout after the
merge**, and in every new worktree after the usual data links. The fixtures are frozen ROM data, the same for both
trees. Case files that name fixtures as `${ROOT}/gamecore/...` or `${DUMPS}/../gamecore/...` were left as they
are: they read the reference's fixtures, which is the same data (and `${DUMPS}/..` resolves through the `dumps`
symlink to the main checkout in a worktree, where `game/` does not exist before this merge).

**One switch: `GC_TREE`.** `gamecore` (default; nothing changes for existing users), `game`, or an absolute path
(a scratch copy; it must sit in a repo root whose `tools/` it can reach, see `gobj.shadow_root`).

- Shell tools source `tools/refactor/tree.sh` after setting `ROOT`: it sets `GC` (the tree), `GC_TREE_NAME`,
  exports `GC_TREE` as an absolute path for every tool they start, and gives `gc_tree_default DIR` (a tool's
  default build dir: `DIR` for gamecore, `DIR-<tree>` otherwise) and `gc_tree_claim DIR` (a build dir holds one
  tree's objects: `DIR/.gc_tree` records it, and a dir of the other tree is refused — make compares only
  timestamps and would link the other tree's objects as they are).
- Python tools: `GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')`, `GCN` its basename;
  `'gamecore-build'` defaults became `GCN + '-build'`.
- `game/` scripts know their tree: every `game/**/*.sh` exports `GC_TREE=<its own tree>` (derived from `$0`),
  `game/ported/Makefile` exports `GC_TREE := $(GC)` (so `tools/port/merge.py` and `regcheck.py` merge game's
  sources), build dirs default to `${TMPDIR}/game-build` (suites), `/tmp/boot-build6-game` (boot), and code
  paths `$ROOT/gamecore/...` became `$ROOT/game/...`. `game/run_all.sh` claims its build dir.

What was switched:

| path | how |
|---|---|
| `game/run_all.sh`, every `game/*/test.sh` | self-locating as before; own build dir `game-build`; `GC_TREE` exported |
| `tools/playable/run` (runner build) | `tree.sh`; default build dir `/tmp/boot-build6-<tree>`; claims it; new `--build-only` |
| `tools/playable/playthru_gate.sh`, `run --modes` | through `tools/playable/run` (set `GC_TREE`, `GC_BUILD_DIR`) |
| `tools/gate/` pak, no_rom, app_selftest, playable_keys, first_frame_keys, shipped, standalone*, crash_*, main_thread_oracle, walls_rom | `tree.sh`; per-tree defaults; the app library path `.gamecore` / `.gamecore-<tree>`; claims where `GC_BUILD_DIR` is required |
| `tools/port/` merge, regcheck, report, mutgate, mutgate_w2, stubs, rename, gather_cases, fninfo, status, w2_evidence.sh, xcheck_w2.sh | `GC_TREE` |
| `tools/coverage/` reachmap, shipped, lane_evidence; `tools/render/` mutate_live, mutate_blend; `tools/objects/mutants.sh`; `tools/playable/mdis.py` | `GC_TREE` |
| Mac app | `scripts/build_gamecore.sh` (`tree.sh`, `/tmp/app-build-<tree>`, `.gamecore-<tree>/`), `Package.swift` reads `GC_TREE` (include paths and library dir): `GC_TREE=game ./build.sh` |
| Windows app | `build.sh` + `scripts/build_gamecore.sh`: `tree.sh`, `.gcbuild-<tree>`, `.gamecore-<tree>`, `build-<tree>/` |

Not switched (they generate or audit the reference, which stays in `gamecore/`): the porting-era generators
(`tools/port/{port,gen_all,discover,capmaps,empty,discrim,hwonly,replaced,mutate,mutarchive,mut_hand_x,functable,
evidence_ctx,newcaps}.py`, `tools/port2/`), `Rush2049-Mac/scripts/make_snapshots.sh`, `tools/plan/`. The
mutation suites stay with the reference (docs/121 sec. 4); `game/` still carries them and they run on `game/`
when asked.

**Caveat.** `gamecore/` scripts cannot be changed, so they do not set `GC_TREE`. With `GC_TREE=game` exported in
the shell, `gamecore/ported/test.sh` would merge game's sources through `tools/port/merge.py`. Leave `GC_TREE`
unset for gamecore work (game's scripts set it themselves).

Checks: `gamecore/run_all.sh -j 5` with the switched tools: 21 / 0 / 2 (the first run had 4 failures caused by editing tool scripts while it ran: bash reads scripts as it goes; the 4 suites re-run: PASS). `game/run_all.sh -j 5`: 21 / 0 / 2 with no compile touching `gamecore/` (sec. 1). Both Mac app libraries (`.gamecore/`, `.gamecore-game/`) built in one worktree; `swift package dump-package` and `swift build -v` show the `game/` include dirs and `.gamecore-game` with `GC_TREE=game`, the `gamecore/` ones without it. Windows: syntax-checked only (no llvm-mingw on this Mac).

## 3. G-obj: `tools/refactor/gobj.py`

```
tools/refactor/gobj.py                       # base gamecore/, head game/: the changed files
tools/refactor/gobj.py --base-rev main       # base = game/ at a revision (what a lane runs; gate.sh uses the merge base)
tools/refactor/gobj.py --all                 # every production unit, changed or not
tools/refactor/gobj.py FILE...               # only these tree-relative files (and what includes them)
tools/refactor/gobj.py --selftest            # the three proofs below
options: -j N, -v, --keep DIR, --renames TSV, --strict-lines, --allow-unchecked
```

- **Flags come from the builds, not from a copy of them.** A compile database is read per tree with
  `make -n -B -C <tree>/ported lib` (PP_CFLAGS, HAND_CFLAGS, HOST_CFLAGS, the generated merged registry and
  hand-discovery units), `make -n -B -C <tree> lib CSTD=...` (libgamecore.a with the CSTD the app builds pass) and
  the runner's `CF` / `SRCS` from `tools/playable/run`. A unit built by several builds is compared once per
  distinct flag set; a unit whose flags differ between the trees, or that one build has and the other not, is a
  difference by itself.
- **Which units:** files whose bytes differ (or the given list), plus every unit whose `#include` closure reaches
  one (by file name: an over-approximation that costs only time). A changed `.c` no production build compiles (a
  test driver) is compiled with fallback flags (PP_CFLAGS plus its directory); if that does not compile it is
  UNCHECKED (exit 3).
- **Compare:** Mach-O objects from the host `cc`; every section except `__DWARF`, bytes and relocations (offset,
  type, pc-rel, length, target symbol or section). `-ffile-prefix-map` maps the tree, the build dir and the repo
  root to fixed tokens, so `__FILE__` and tree locations do not count. `__LINE__` is neutralised
  (`-D__LINE__=0`): it only feeds the stub / check reports (`GC_STUB`, `GC_CHECK`, in 9 production files), so a
  moved line is no change; `--strict-lines` keeps it. Code differences are reported per function (each `__text`
  symbol's bytes and relocations, paired by name; `--renames old<TAB>new` pairs renamed functions).
- **Proof (`--selftest`, on `input/input.c`):** identical copy: PASS; a comment block, blank lines, extra spaces,
  `return (v);`, `(-(scale))` and a reformatted `for` header: PASS (the inserted lines move a `GC_STUB` line);
  the remap loop bound `19 -> 18`: FAIL, `__TEXT,__text: _in_pad_read: 1 bytes differ, first at +0x1FD`.
- Full identity gamecore vs game (`--all`): 1769 identical compile pairs in 62 s at -j 6.

Limits: Mach-O only (the owner's Mac; an ELF reader would be needed on Linux). A rename that also changes a
registry name string changes `__cstring` and is reported as a data difference. Over-approximated include
closure.

## 4. G-ram: `tools/refactor/gram.py`

```
tools/refactor/gram.py                       # gamecore/ vs game/, every session
tools/refactor/gram.py --determinism         # game/ against itself
tools/refactor/gram.py --sets modes|playthru|pak --only NAME,...   -j N (default 5)   --work DIR
tools/refactor/gram.py --selftest
```

- **Runner side** (`tools/playable/run.c`, shared by both trees): `--ram-hash FILE` writes `field rdram_hash
  scratch_hash` at the start of every retrace hook (a 4-lane 64-bit multiply-xor hash of the 8 MB mirror and the
  256 KB scratch region, about 0.5 ms per field); `--ram-dump-at FIELD PREFIX` writes `PREFIX.rdram` and
  `PREFIX.scratch` at the same point. `tools/playable/run --build-only` builds and prints the runner path.
- **Sessions:** the modes scripts (`tools/playable/scripts/*.txt`, their `# fields`), the playthrough scripts
  (`scripts/playthru/*.txt`), and the pak sessions (`scripts/pak/*.txt`, `--pak-env`, the field counts of
  `tools/gate/pak.sh`) — 22 sessions, 140876 fields. Resources: `Rush2049-Mac/Resources` (or
  `$RUSH_RESOURCES`), the same folder for both runs.
- **Compare:** per-field hashes; then, on the first differing field, both sessions are replayed to that field
  with `--ram-dump-at`, and the differing ranges are printed (gaps under 16 bytes merged) with names: the state
  map `tools/refactor/state_map.tsv` when it exists (phase 0 lane building it), `tools/port/data/fninfo.tsv`, and
  the decomp's `symbol_addrs.us.txt` when present (names only). A run that stops earlier, or ends differently
  (SUMMARY / DIED / TIMEOUT, exit code), fails too. Sessions run in parallel, longest first; each session's two
  runs run one after the other.
- **Determinism:** checked first (`--determinism`: one runner, two runs of every session): all 22 sessions identical at every one of 140876 fields, RDRAM and scratch, and the same end. The runner is deterministic (the N64 threads are scheduled by the boot kernel, input comes from the scripts, no wall clock reaches game state), so nothing had to be fixed. Hashing costs about 0.5 ms per field (race: 2 s without, 3 s with).
- **Proof (`--selftest`, `race` session):** an identical scratch copy of `game/`: PASS (2400 fields). A copy whose
  frame counter 0x80142AFC skips one value at 500 (`boot/boot_spine.c`): FAIL at field 1000, the first field
  after game frame 500, `rdram: 1 differing bytes in 1 range(s)`, `0x80142AFF ... base f5 / head f6`, scratch
  identical.

Limits: compares what the scripts exercise (as the existing gates do); a state change that never shows in RDRAM
or scratch (host-only statics) is outside it; the hash file of a TIMEOUT run is cut where the run stopped.

## 5. The gate: `tools/refactor/gate.sh`

```
tools/refactor/gate.sh [--phase 1|2] [--base-rev REV] [-j N] [--quick]
```

1. G-obj, `--base-rev <merge-base of HEAD and main>`: required in phase 1, reported in phase 2.
2. G-ram, gamecore vs game, every session: required in both phases. `--quick` runs the modes sessions only (for
   iterating, never for a merge).

Exit 0 iff the required parts pass. The ROM oracles and whole-game gates (`game/run_all.sh -j 5`, docs/121 sec. 4)
still run before every merge. **Run time** (-j 5, the owner's Mac, shared with other lanes): G-obj a few seconds for a handful of files (the compile database itself takes about 2 s per tree), 46-62 s for every unit; G-ram 164 s (about 85 s to build both runners side by side, then the longest playthrough session pair, about 50 s, at -j 5). The whole gate: about 3.5 minutes.

## 6. Files

- `game/` (new), `.gitignore`, `Rush2049-Mac/.gitignore`, `Rush2049-Win/.gitignore`
- `tools/refactor/{tree.sh, link_game_data.sh, gobj.py, gram.py, gate.sh}` (new)
- `tools/playable/run`, `tools/playable/run.c` (`--build-only`, `--ram-hash`, `--ram-dump-at`)
- the tools of the table in sec. 2; `Rush2049-Mac/{Package.swift, scripts/build_gamecore.sh}`,
  `Rush2049-Win/{build.sh, scripts/build_gamecore.sh}`

## 7. For the owner / next lanes

- **After the merge:** run `tools/refactor/link_game_data.sh` once in the main checkout (and in each new worktree
  after the usual data links), or game's suites SKIP / FAIL on missing fixtures.
- **Phase 1 lanes:** `tools/refactor/gate.sh` (phase 1) before merging, plus `game/run_all.sh -j 5`. G-obj
  compares `game/` at the merge base with the lane's tree; renames: `GOBJ_ARGS="--renames file.tsv"`.
- **Phase 2 lanes:** `tools/refactor/gate.sh --phase 2` (G-obj reported, G-ram required).
- **Proposal:** fixture references inside `game/` case files stay `${ROOT}/gamecore/...` (frozen data, shared). If
  the owner wants `game/` fully self-contained, they can be rewritten mechanically once `game/` is on main (the
  `${DUMPS}/..` form needs main's `game/` to exist).
- **Proposal:** G-obj neutralises `__LINE__` by default (only stub / check reports use it).
- Not covered by G-ram: the online screens (`scripts/online`, `--online`) and `sbs`; the ROM oracles and the other
  whole-game gates still run per merge.
- Nothing found that blocks determinism or the two-tree build.
