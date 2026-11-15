# 131 — phase 0 lane C: the rewriter (`tools/refactor/rush-rewrite`)

Scope: docs/121 sec. 5 phase 0, "the rewriter": a source-to-source tool on a real C parser, with the phase-1
passes (docs/121 sec. 5 phase 1, item 1) implemented and tested, a rename pass for later phase-1 work, and the
interface of the phase-2 state-map pass. Nothing under `gamecore/` changed: every run here works on scratch copies.
The mass rewrite of `gamecore/` is **not** committed (sec. 7 has its results); the tool, its tests and the pilot
evidence are.

## 1. Result

| | |
|---|---|
| tool | `tools/refactor/build/rush-rewrite`, C++ on clang libtooling (Homebrew LLVM 23.1.1), built by `tools/refactor/build.sh` |
| passes | (a) `casts`, `parens`; (b) `hexfloat`; (c) `stmtexpr`; (d) `rename` (TSV); (e) `statemap`: interface only (sec. 5) |
| parse | every file with the arguments the build uses (`gen_compdb.py`: compile_commands.json from `make -n` of the real Makefiles) |
| tests | `tools/refactor/tests/test.sh`: engine self-test (11 checks), 6 golden cases with idempotence and object identity, a negative control: PASS |
| pilot | 7 files (wave-2 override, 4 generated, 1 musyx, 1 hand-written): **7 / 7 identical objects**, 1.5–19.5 % fewer characters (sec. 6) |
| whole tree | 1,919 files: 1,583 rewritten, 326 unchanged, 10 not parsed (external headers). Before the gate 1,565 identical objects and 18 different (all pass c); after the gate **1,583 / 1,583 identical**, 0 warning changes. 13,032,553 -> 12,080,844 characters (-7.3 %) |
| determinism | two full runs from fresh copies, `-j 8` and `-j 3`: byte-identical output trees, reports and gate tables; the tool on its own output and the gated pipeline on its output change nothing (sec. 7.2) |
| parser gaps | none in game code; 10 tool files that need headers from outside the repo (mupen64plus plugin headers, the Mac app's `gcb.h`) are not parsed and so not rewritten (sec. 7.3) |

## 2. How to run

```
tools/refactor/build.sh                                   # -> tools/refactor/build/rush-rewrite (+ .env: resource dir, SDK)
tools/refactor/tests/test.sh                              # unit/golden tests
cp -R gamecore /scratch/new/ && cp -R gamecore /scratch/orig/
python3 tools/refactor/run.py --tree /scratch/new/gamecore --gate /scratch/orig/gamecore -j 8 [FILE ...]
python3 tools/refactor/objcmp.py --orig /scratch/orig/gamecore --new /scratch/new/gamecore [REL ...]
tools/refactor/pilot.sh  [SCRATCH]                        # sec. 6, writes tools/refactor/pilot/
tools/refactor/massrun.sh [SCRATCH]                       # sec. 7: whole tree, twice, idempotence
tools/refactor/bisect.sh ORIG/gamecore REL                # which pass changes a file's object code
```

`run.py` rewrites **in place** under `--tree`; point it at a scratch copy. Its outputs (`--out`, default next to the
tree): `compile_commands.json`, `report.tsv` (per file: status, error, bytes before/after, edits per rule, notes),
`gate.tsv`, `stderr.log` and `manifest.json` (sec. 4.3). Single files: `rush-rewrite -p compile_commands.json
--passes=casts,parens --stdout FILE`. Rename: `rush-rewrite -p ... --rename=map.tsv FILE...` (sec. 4.4).

## 3. Design

### 3.1 Parser choice: libtooling (C++), not the libclang C API

The Python bindings are not installed and installs are not allowed, so the choice was between the libclang C API
and libtooling. libtooling was chosen because the passes need semantic facts the C API does not expose:
`ImplicitCastExpr` nodes and their types (what conversion the context applies), `CStyleCastExpr::getSubExprAsWritten`,
the usual-arithmetic-conversion and promotion helpers of `ASTContext`, integer constant evaluation
(`EvaluateAsInt`), `APFloat` for exact float round trips, and the parent map. The tool links the Homebrew
`libclang-cpp.dylib` and `libLLVM.dylib`; build time is about 15 s. clang's `Rewriter`/`Replacements` are not used for
applying edits, for the reason in sec. 3.3.

### 3.2 Parsing exactly as the build compiles

`tools/refactor/gen_compdb.py` writes compile_commands.json by dry-running the build itself (`make -n -B`), not by
retyping flags:

| source | entries | what |
|---|---:|---|
| production | 1,688 | `gamecore/Makefile lib` with the Mac app's `CSTD` (`Rush2049-Mac/scripts/build_gamecore.sh`: `-std=gnu11 -I ported/rt -I ported`), `gamecore/ported lib` (the merged production registry, docs/071: wave-1 and wave-2 production ports with `PP_CFLAGS`, hand adapters with `HAND_CFLAGS` + `-DPP_HAND_HAVE_*`, `HAND_SRCS` with `HOST_CFLAGS -std=c11`) |
| validation | 103 | `gamecore/ported oracle stubscan shimcheck shimoracle regcheck`, each `gamecore/wave2/<batch> lib oracle` (unvalidated drafts, oracle support) |
| fallback | 128 | everything no Makefile compiles (test drivers, tools): the flags of its tree plus `-I` of its directory and parents |

First source wins. `--rebase DIR` writes the same database for a scratch copy. The parser gets those arguments plus
`-fsyntax-only`, the Homebrew resource dir and the Xcode SDK as sysroot (Homebrew clang's default sysroot is wrong on
this machine). The production compiler is Apple clang (`cc`); the parser is Homebrew clang 23. Both accept the
code; a dialect difference would show up as a parse error (none did in game code) or in the object gate.

A file whose parse has any error is never rewritten. The tool parses again after every round of every pass, and a
round that produces code that no longer parses aborts the file with an error (never seen).

### 3.3 Edits: whole tokens, sorted, verified

A pass only *proposes* edits on the main file: delete whole tokens, or replace a token range with new text. Anything
whose location is inside a macro expansion is skipped (macro bodies and macro arguments alike). The engine
(`apply_edits`):

1. sorts the edits by (start offset, end offset, pass): the order never depends on traversal or hash-table order;
2. **fails the file loudly on any overlap** (two edits touching the same token), naming both edits;
3. rebuilds the text from the raw token stream: the bytes between kept tokens (whitespace, comments, line
   continuations) are kept verbatim; around deleted tokens it keeps the left-hand spacing, or all of it when it holds
   a newline or a comment; it inserts one space where two tokens would otherwise paste (`a-(-1)` -> `a- -1`,
   `return(x)` -> `return x`);
4. re-lexes the result and checks that the token sequence is exactly the planned one (the kept tokens plus the
   replacement tokens). Any mismatch fails the file.

That is why clang's `Rewriter` is not used: nested removals (`((u32)((u32)(0)))`) are many small deletions in one
round, and the token-level verification gives a cheap proof that nothing but the planned tokens changed.

### 3.4 Rounds, idempotence, determinism

A change whose validity depends on a neighbour that changes in the same round waits: the cast pass marks the
cast's context, its operand and its children as touched, so a sibling operand or an inner cast is decided only after
the next parse. Each pass repeats until it proposes nothing; the pipeline (`stmtexpr, casts, parens, hexfloat`)
repeats until the file stops changing. The fixed point is the output, so a second run changes nothing by
construction (checked in sec. 7.2). Files are independent and processed in sorted order within each chunk; `run.py`
sorts its report and manifest by path, so neither depends on `-j` or scheduling.

## 4. The passes

### 4.1 (a) `casts` and `parens`

`casts` removes an explicit cast `(T)E` only when it is a no-op under C's rules: the cast is **value-preserving** for
`E` (identity; integer widening of the same signedness; unsigned to a wider signed type; `float` to `double`; an
integer constant whose value fits `T`), **and** the context converts the uncast operand to exactly the type it
converts the cast result to now. The contexts handled:

| rule | context | condition |
|---|---|---|
| identity | anywhere but `sizeof` | `T` is the operand's type (scalar, not a bit-field) |
| arith-conversion | operand of `* / % + - < > <= >= == != & ^ \|` | usual arithmetic conversions of (promoted operand, other operand) give the operator's current computation type |
| shift-promotion / shift-count | `<<` `>>` | left: promotion gives the same type; right: value-preserving |
| unary-promotion | `-` `~` `+` | promotion gives the same type |
| truth | `if/while/for/do/?:` conditions, `!`, `&&`, `\|\|` | value-preserving keeps zero-ness |
| argument / assign / init / return / cast-chain | prototyped parameter, `=` RHS, initializer, `return`, operand of another cast | the target type is what the cast result is converted to now |

Kept on purpose, because they carry meaning: casts that change signedness (`(u32)i * 4u`), that narrow a non-constant
(`(s8)i`), that convert between integer and floating point (`(f32)raw * range`, `(s32)f`), widenings that change an
operation's type (`(i64)a * b`), variadic arguments (default promotions), compound-assignment operands, enums,
`_Bool` and pointer conversions other than identity.

`parens` removes a pair of parentheses when the child's precedence is enough for its slot (operand side,
associativity, call arguments and initializers at assignment level, statement and condition level). It keeps
parentheses that readers (and `-Wparentheses`) expect: bitwise operators mixed with other operators (`(a & b) | c`,
`(a << 2) + 1`), `&&` under `||`, a conditional nested in a conditional, an assignment used as a condition
(`if ((a = b))`), a bitwise or arithmetic `?:` condition (`(n & 1) ? a : b`), callee parentheses and `sizeof`
operands, and **floating-point chains of equal precedence** (`(a + b) + c`: the evaluation order the result depends
on stays visible; this rule came from reviewing the hand-written diffs, e.g. `physics/helpers.c`).

### 4.2 (b) `hexfloat`

A hex floating literal becomes the shortest decimal (`%.Ng`, N = 1..17) that `APFloat` parses back to the
**identical bit pattern in the literal's own type** (float or double; long double is left alone and reported).
The suffix is kept, the form always has a `.` or an exponent: `0x1.0000000000000p+0f` -> `1.0f`,
`0x1.47ae14p-7f` -> `0.01f`, `0x1.fffffe0000000p+127f` -> `3.4028235e38f`, `0x1.0000010000000p+0f` -> `1.0f` (that hex
value is a float tie that rounds to even). No denormal hex floats occur in the code; denormal decimals compile
without warnings under `-Wall -Wextra` anyway.

### 4.3 (c) `stmtexpr`

The generator's read-modify-write statement expressions are inlined:

```
({ u32 _t3 = 0x80156944u; pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) | (s32)(held))); })
    -> pp_st_s32(0x80156944u, pp_ld_s32(0x80156944u) | held)                   (after casts/parens)
({ u32 _t1 = ((u32)(0x80111960u)); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o - 1); pp_st_u8(_t1, _n); _o; });
    -> pp_st_u8(0x80111960u, (u8)(pp_ld_u8(0x80111960u) - 1));                 (value discarded only)
```

Proven identical on the AST, with the same memory accesses and calls, the same number of times, in the same order:

- the body is declarations of generated temporaries (`_name`, local, scalar, initialised, only ever read), one
  effect statement that is a call to `pp_st_*`, and optionally a trailing bare temporary, allowed only when the
  statement expression's value is discarded (it is a statement);
- the effect's arguments, after substitution, have no side effects and no calls except the pure loads `pp_ld_*`,
  so no store or call moves relative to a load;
- a temporary whose initialiser contains a load is used exactly once (a load is never dropped or duplicated); one
  used several times (the address `_t`) has an initialiser with no load, call or side effect (constants, locals,
  arithmetic), so repeating its text repeats no memory access. Effective purity is tracked through chains
  (`_n` built from `_o`).
- the initialiser's type must equal the temporary's type, or the substitution is wrapped in `(T)(...)`;
- no comment is lost: comments inside the copied initialiser and effect travel with them (a trailing field comment
  such as `232 /*.flags*/` too); a comment anywhere else keeps the statement expression.

Left alone and why (from the whole-tree run): post/pre-increment statement expressions whose value is used
(1,023, e.g. the display-list pointer bump `({ ... _n = _o + 8; pp_st_u32(_t1, _n); _o; })`: a clearer form needs a
helper such as `pp_postadd_u32(addr, 8)`, which is a runtime change, so a later phase), addresses that contain a
load (140), operands with a call (8).

Equivalent is not always identical: on 18 files (sec. 7.1) clang's optimiser produced different (equivalent, once shorter) code
after the temporary was gone, e.g. two `mov wN, #0` with swapped destination registers in
`championship_standings`. The object gate (sec. 4.5) drops the pass for exactly those files.

### 4.4 (d) `rename`

`--rename=map.tsv`, columns `old <TAB> new [<TAB> kind [<TAB> scope]]`, `kind` = `function | global | static | local
| any`, `scope` = the enclosing function for `local`, the file name for `static`. It renames the declaration (every
redeclaration) and every reference, resolved by clang (the `x` of one function is not the `x` of another). It fails
the file when the new name already names another declaration in the translation unit, or when an occurrence is
inside a macro body (renaming the macro would rename every expansion). Strings and comments are not code and stay
(`pp_fault("pp_func_800C9590", 0)` keeps its text; registry name strings are data for the later function-name pass to
handle explicitly). A declaration in another file (a header) is reported in the notes; headers are renamed by running
the pass over them as part of the tree. Tested in `tests/cases/rename.*`: same `__text`/`__cstring` bytes, only symbol
names differ.

### 4.5 The object gate (`objcmp.py`, `run.py --gate`)

A minimal check, not the official G-obj gate another lane builds: each changed file is compiled from the original
and the rewritten tree with its production command from compile_commands.json and the build's compiler (`cc`, Apple
clang 21), adding only `-ffile-prefix-map=<tree>=/gamecore` so path strings match. Results: `identical` (byte-equal
`.o`), `same-code` (bytes differ but every section's contents, relocations, symbols and section headers are equal per
`llvm-objdump -s -r -t -h`), `DIFFERENT`, `orig-fails`, `new-fails`. Warning lines are counted on both sides (a
hand-written file built with `-Wall -Wextra` must not gain any).

With `--gate`, a `DIFFERENT` file is redone from its original with smaller pass sets, largest first, in a fixed order
(all subsets of the pass list by size, then in pass-list order); the first set that compiles identically is kept,
else the file is restored. That is docs/121's phase-1 rule ("a change that doesn't is moved to a later phase") applied
automatically, per file. `bisect.sh` shows which single pass changes a file.

### 4.6 Provenance (`manifest.json`)

Every `run.py` run writes: the tool commit and whether the tool's sources are dirty, the sha256 of the tool binary
and of `rewrite.cpp`, the LLVM prefix and `clang --version`, the resource dir and SDK, the pass list (or the rename
TSV and its hash), the sha256 of the compile database, the per-file input and output sha256, the output tree hash,
and the gate results with the passes kept per file. `run.py` aborts if the tool binary changes during a run.

## 5. (e) The state-map pass: interface (design only)

For phase 2. Input: `tools/refactor/state_map.tsv` (lane B, docs/130). This pass relies only on its documented
columns: `addr` (a scalar address, or `base+offset` of an array record 0), `size`, `c_type`, `struct_path`
(`arr[i].field`, `arr[i].field[j]`, or a scalar name), `name`, plus `confidence` and `flags` for filtering.

```
rush-rewrite -p compile_commands.json --passes=statemap --state-map=tools/refactor/state_map.tsv
             [--min-confidence=high|medium|low] [--macros=LD,ST] FILE...
```

Matching, on the AST of the phase-1 output:

1. Every call to `pp_ld_<t>(A)` / `pp_st_<t>(A, V)` (and `pp_copy`/`pp_zero` later) whose address argument `A`
   normalises to the linear form `C + Σ s_k · e_k` (constants folded through `+`, `*` by a constant, casts to
   `u32`, comment-annotated offsets) is a candidate. Anything else (pointer loads, non-linear) is reported and left.
2. Scalar: no index terms; `C` equals a scalar row's `addr` -> `LD(name)`.
3. Array: one index term with stride `s`; choose the row whose base `B` gives `0 <= C - B < s` and whose field
   offset is `C - B` (the stride comes from the code, so no stride column is needed; a second term with an inner
   stride selects `field[j]`). Emit `LD(arr[e].field)`, with `e` the index expression as written (`(u32)i` -> `i`
   only where casts proves it a no-op).
4. Types: the accessor width and kind (`pp_ld_f32`: 4, float) must equal the row's `size`/`c_type`; a mismatch or a
   row flagged `union?` is not rewritten and is reported (docs/121 sec. 7: real unions become C unions first).
5. Only rows at or above `--min-confidence` are used; the default is `high`.
6. Output: `LD(f)` / `ST(f, v)` macros from a generated `game/state/state.h` that expand to the same
   `pp_ld_<t>`/`pp_st_<t>` call on the field's RDRAM address (offsetof over a struct laid at the ROM address, with
   `static_assert`s on sizes and offsets), so G-obj often still holds and G-ram always does.
7. Same engine guarantees as sec. 3: token edits, macros skipped, overlap = failure, idempotent (a rewritten access
   no longer matches step 1).

## 6. Pilot

`tools/refactor/pilot.sh` (evidence in `tools/refactor/pilot/`: `stats.tsv`, `report.tsv`, `gate.tsv`, `objcmp.tsv`,
`manifest.json`, one `.diff` per file). Passes `stmtexpr,casts,parens,hexfloat` with the gate, on copies.

| file | kind | chars before | after | saved | object |
|---|---|---:|---:|---:|---|
| wave2/ui/overrides/func_800E7038.c | hand-fixed wave-2 override | 9,611 | 8,417 | 12.4 % | identical |
| ported/gen/render/func_8008A46C.c | generated | 4,423 | 3,560 | 19.5 % | identical |
| ported/gen/physics/physics_friction_apply.c | generated | 10,754 | 9,504 | 11.6 % | identical |
| ported/gen/camera/viewport_scale.c | generated | 2,394 | 2,113 | 11.7 % | identical |
| wave2/musyx/gen/audio_bus_mix.c | generated (musyx) | 12,754 | 10,575 | 17.0 % | identical |
| race/drone_catchup.c | hand-written subsystem (`-Wall -Wextra`) | 12,453 | 12,257 | 1.5 % | identical, warnings 0 -> 0 |
| ported/gen/game_loop/championship_standings.c | generated; gate case | 4,763 | 4,061 | 14.7 % | identical with `casts,parens,hexfloat` (`stmtexpr` dropped by the gate) |

Line counts do not change: the passes never reformat. Excerpts (before / after):

```c
/* func_800E7038.c */
((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
if ((((s32)(pp_ld_s8(((u32)(0x8011195Cu))))) != 0))
for ((i = (s32)(0)); (i < 4); (i++))
pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/), 0x0.0p+0f);
(x = (f32)(pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((((((u32)(0x80149AF8u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))), ((s32)(pp_ld_s8((((((u32)(0x80149B50u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))))));
({ u32 _t2 = 0x8015694Cu; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(pp_ld_s32((0x80156998u + (u32)(i) * 4u))))); });
({ u32 _t1 = ((u32)(0x80111960u)); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o - 1); pp_st_u8(_t1, _n); _o; });

(s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497A8u), pp_ai(0), pp_ai(1));
if (pp_ld_s8(0x8011195Cu) != 0)
for (i = 0; i < 4; i++)
pp_st_f32(0x80156958u + (u32)i * 8u + 4 /*.unk4*/, 0.0f);
x = pp_func_800C9590(1.0f, (f32)pp_ld_s8(0x80149AF8u + (u32)i * 2u + 0 * 1u), pp_ld_s8(0x80149B50u + (u32)i * 2u + 0 * 1u));
pp_st_s32(0x8015694Cu, pp_ld_s32(0x8015694Cu) | pp_ld_s32(0x80156998u + (u32)i * 4u));
pp_st_u8(0x80111960u, (u8)(pp_ld_u8(0x80111960u) - 1));

/* physics_friction_apply.c */
if (((node >= 0) && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 0 /*.type*/)))) != 0)))
if (node >= 0 && pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 0 /*.type*/) != 0)

/* audio_bus_mix.c */
u32 result = (u32)(((u32)(0)));          while ((size != ((u32)(0))))      switch ((value & ((u32)(7))))
u32 result = 0;                          while (size != 0)                 switch (value & 7)

/* race/drone_catchup.c (hand-written) */
f32 max_brake = 0x1.ccccccp-1f - place_scale * ((0x1.333334p-1f - 0x1.99999ap-4f) * diff_scale + 0x1.99999ap-4f);
f32 max_brake = 0.9f - place_scale * ((0.6f - 0.1f) * diff_scale + 0.1f);
s16 col = (s16)pp_ld_s8(G_HCOL);  ->  s16 col = pp_ld_s8(G_HCOL);
```

What phase 1 leaves for later phases is visible in the excerpts: `(u32)i` (a signedness change), `+ 0 * 1u` (an
arithmetic simplification, not a syntactic one), the `(s32)` on a discarded call result, and the raw addresses
(phase 2).

## 7. The whole tree (dry run, not committed)

Command: `EVIDENCE=tools/refactor/mass tools/refactor/massrun.sh` (all copies in scratch; evidence in
`tools/refactor/mass/`: `summary.txt`, `manifest_{ungated,A,B}.json`, `report.tsv`, `gate.tsv`,
`objcmp_{ungated,gated}.tsv`). Tool commit dbeaa18 (manifests: `tool_source_dirty: false`), Homebrew clang 23.1.1, passes `stmtexpr,casts,parens,hexfloat`.

### 7.1 Results

| | files |
|---|---:|
| `.c` files under gamecore/ | 1,919 |
| rewritten | 1,583 |
| unchanged (nothing to do: mostly hand-written C) | 326 |
| not parsed (sec. 7.3) | 10 |
| changed files, objects before the gate | 1,565 identical, **18 DIFFERENT**, 0 fail to compile |
| changed files, objects after the gate | **1,583 identical** (18 keep `casts,parens,hexfloat`, without `stmtexpr`) |
| warning count changed (hand-written `-Wall -Wextra` files included) | 0 |

The 18 files where pass c changes codegen (each `DIFFERENT->subset casts,parens,hexfloat` in `gate.tsv`):
`ported/gen/audio/entity_flags_apply.c`, `camera/camera_target_track.c`, `camera/func_80092278.c`,
`game_loop/championship_standings.c`, `inflate/func_800A9054.c`, `inflate/func_800A9710.c`,
`objects/race_drone_catchup.c`, `physics/car_crash_detect.c`, `physics/car_crash_response.c`,
`race/car_spawn_at_checkpoint.c`, `race/func_800D1AB0.c`, `render/high_scores_display.c`, `unknown/func_80091FBC.c`
(all under `ported/gen/`), and `wave2/musyx/gen/audio_channel_setup.c`, `audio_effect_setup.c`, `func_8001671C.c`,
`func_8001D944.c`, `func_8001DA74.c`. The differences seen are register-allocation swaps and slightly different
(once shorter) instruction sequences after the temporary disappears; behaviour is the same by the argument of sec.
4.3, but the phase-1 rule wants identical objects, so the gate drops pass c there. No file failed for casts,
parens or hexfloat.

Edits proposed (before the gate; `report.tsv`): casts 75,752 (identity 40,668, arithmetic conversion 24,527,
argument 7,663, assignment 1,308, shift 862, cast chains 207, return 257, initializer 144, truth 94, unary 22);
parentheses 267,938; hex floats 3,113; statement expressions 1,501 (1,207 value form, 294 discarded form).

What is left in the gated output, by simple text counts over the tree:

| | before | after |
|---|---:|---:|
| characters | 13,032,553 | 12,080,844 (-7.3 %) |
| `((` | 149,652 | 17,584 |
| `(u32)(` | 70,843 | 10,764 |
| hex float literals | 3,114 | 1 (inside a comment, `race/stunt_frame.c`) |
| `({ u32 _t` statement expressions | 2,675 | 1,455 |

The statement expressions left: value-used increments (about 1,020), addresses that contain a load (about 140),
operands with a call (8), and the 18 gated files.

### 7.2 Determinism and idempotence (coordinator requirement)

| check | result |
|---|---|
| run A (`-j 8`) vs run B (`-j 3`), each from a fresh copy, gate on | output tree hash equal (`find -name '*.c' \| sort \| shasum`): `9f5b4efb…18f1` for both (and for an earlier, independent run of the same commit), the ungated tree `46b0356c…3884`; `manifest.output_tree_sha256` equal; `report.tsv` and `gate.tsv` byte-identical |
| idempotence 1: the tool (no gate) on its own ungated output | tree hash unchanged |
| idempotence 2: the gated pipeline on A's output | tree hash unchanged |

By construction: edits are sorted by (offset, end, pass) and any overlap fails the file (sec. 3.3); traversal is the
AST order; files are independent and reports are sorted by path; the gate tries pass subsets in a fixed order;
`run.py` aborts if the tool binary changes during a run. An earlier run of mine was discarded for exactly that reason
(the tool was rebuilt while it ran), which is why the check exists.

### 7.3 What the parser could not handle

Nothing in game code. The 10 files not parsed are emulator and harness tools that include headers from outside the
repo: `ported/coverage/{1,2,3}/.../m64*.c`, `cov1*.c` (mupen64plus plugin headers, `m64p_common.h`) and
`physics/tools/wall_dumps.c` (the Mac app's `gcb.h`). They have no compile command in any Makefile, so they get the
fallback flags; with the right `-I` they would parse. GNU statement expressions, `__attribute__((cleanup))`,
`__builtin_expect`, hex floats and the rest of the gnu11 the generated code uses all parse with Homebrew clang 23.
Things the passes deliberately skip and report: macro expansions, long-double hex floats (none occur), comments that
a statement-expression rewrite would drop.

## 8. Limits

- Equivalence of the pass rules is argued in sec. 4 and checked per file by the object gate; the gate, not the
  argument, is the proof for phase 1. The gate compiles with this machine's Apple clang 21 for arm64; another
  compiler or target is not covered (G-mips, docs/121 sec. 2.7, is a later gate).
- Code inside macro expansions is never touched (`tests/cases/macros.c`).
- `stmtexpr` handles only the generator's shapes (`_name` temporaries, a `pp_st_*` effect); value-used
  increments wait for a runtime helper.
- The gate works per file and per pass, so one pass-c site that changes codegen keeps the whole file's pass-c
  rewrites out (18 files). A finer per-site gate is possible if those files matter.
- `rename` renames across files only by running over all of them, and leaves strings alone; the registry name
  strings need the function-name pass to decide what they become.
- The parser is Homebrew clang 23 while the build uses Apple clang 21; a construct one accepts and the other does not
  would show up as a parse error or a gate failure. None did.

## 9. Decisions for the owner

1. **Parentheses policy in hand-written code.** The pass removes parentheses that only restate precedence, also in
   hand-written subsystems (`int n = (0.0 <= dn) ? ...` -> `0.0 <= dn ? ...`), but keeps floating-point chains and
   bitwise/conditional groupings. If hand-written files should keep their authors' parentheses entirely, run only
   `casts,hexfloat,stmtexpr` on them (one flag).
2. **The 18 files where pass c changes codegen** stay at casts/parens/hexfloat in phase 1. Accept, or allow
   "equivalent but not identical" for these with a G-ram run instead of G-obj (docs/121 says move them to a later
   phase; that is what the gate does now).
3. **Value-used increments** (1,023 sites): a helper like `pp_postadd_u32(addr, n)` in the updated version's runtime
   would make them one call each; it is a runtime change, so it belongs to phase 2 or later.

## Owner decisions (2026-11-15)

1. The parens pass runs on every file, hand-written ones included (it already keeps the parentheses that help a
   reader: mixed bitwise operators, float chains, conditions on `&`).
2. The 18 files where pass c (stmtexpr) changes the object code skip that pass in phase 1; they are handled in
   phase 2, where identical RAM (G-ram) is the standard.
