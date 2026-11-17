# gamecore/ported/overrides — hand fixes for generated ports

`gen/` is a build output of `tools/port/gen_all.py` and is overwritten on every
regen. **Never edit it.** A hand fix to one function goes here, as
`overrides/<name>.c`, and replaces that function's generated body:

- **Build**: `gen/sources.mk` lists `overrides/<name>.c` instead of
  `gen/<subsystem>/<name>.c` (the generated file is still written, as the
  reference to diff against).
- **Registry**: `gen/registry.c` points `pp_call(<addr>)` at the override's
  `pp_info_<name>` (marked `/* override */`, origin `'o'`).
- **Callers**: generated callers in the same decomp TU normally embed a static
  copy of a same-file callee; for an overridden callee they instead call the
  override's extern `pp_<name>()` (port.py `extern_direct`), so the fix is seen
  everywhere.
- **Staleness**: the override header records `generated-hash:` (hash of the
  generated body it was forked from). If a later port.py/decomp change alters
  the generated body, `gen_all.py` prints `WARNING: override <name> is STALE`
  and STATUS.md marks it — re-diff and re-fork.

Contract for an override file:
1. Same entry points as the generated file: `pp_<name>` (same host signature),
   `pp_thunk_<name>`, `const PPPortInfo pp_info_<name>` with the same addr/sig/
   ret and origin `'o'`.
2. Header comment: function, ROM address, `generated-hash:`, and the
   **reason** (what the generator gets wrong, with evidence).
3. Validation is the same oracle: `game/tests/oracle/test.sh` runs the override
   against the ROM on every context. If it fixes a known failure, delete the
   line from `known_failures.txt` (the oracle reports it as XPASS until you do).

Start one with:

    tools/port/new_override.py <name> "<reason>"
    $EDITOR gamecore/ported/overrides/<name>.c
    tools/port/regen.sh --test

Prefer fixing `tools/port/port.py` when the defect is a pattern (it then fixes
every function that has it); an override is for one-off cases. An argument-
capture problem (IPA register parameters) is fixed in
`tools/port/data/argmaps.txt`, not with an override.

Currently: one override, `tex_dl_image_get.c` (K&R `return;` on G_ENDDL: the ROM
returns the stale v0, which holds `op` — `move v0,t8` @0x800BDA4C, the 0xDF exit
@0x800BDAA0 does not touch v0; re-read against the retail code 2026-11-08). The former
`path_nearest_point.c` (`best = 0`) is gone: it invented a value; the ROM returns the
uninitialised stack slot `lh v0,6(sp)` @0x800D2CC8, which port.py now models
(tools/port/data/romslots.txt, docs/059 sec. 12).

Rule (doc 056 sec. 9): an override MODELS what the ROM does, read from the
retail code (stale registers, stack slots, wrap-around), never a "sensible"
value. Uninitialised locals are ROM stack slots -> romslots.txt, not an override.
