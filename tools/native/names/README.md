# tools/native/names -- the names of the native model

`game/native/types.h` is generated (`tools/native/gen_native.py`). The names in it come from the state map and the record tables, which name what the
access trace found by an address (`unk_80156994`, `arr_8011B558_t`, `heap_800992AC_5440`, `Car.unk_664`). This directory holds the real names and the
way they are applied; the generator is the one place that applies them.

| file | what |
|---|---|
| `lane1.tsv` .. `lane6.tsv` | the proposals of the six naming lanes (old name, new name, kind, evidence, source), one row per placeholder name that code used |
| `extra.tsv` | names for the placeholders no code names (kernel objects, constants, heap record types): neutral and descriptive, with the reason |
| `decisions.tsv` | the collisions of the lanes: one old name proposed twice (the better-evidenced one), two things that would share a name (qualified; a type that cannot merge gets a descriptive name) |
| `rename.tsv` | `names_merge.py` output: kind, old, new, source, lane, evidence. The only table `gen_native.py` reads |
| `applied.tsv` | `gen_native.py` output: every old name and the name it has now (derived struct names `<new>_t`, merged blocks and types, `NAT_SID_<type>` included) |

Kinds: `root` (a global), `type` (a struct type; `NAT_SID_<type>` follows it), `field` (`OldStruct.member`: members and union alternatives).
Sources: `rushtherock` (a name of the arcade source, names only, where the N64 code does the same thing), `behavior` (named from what the N64 code does),
`alias` (the name code already gave the type through a typedef), `zlib`, `state_map` (a member name an earlier lane gave), `neutral` (a descriptive name:
the code shows no single role).

## Applying

`gen_native.py` applies `rename.tsv` after the model is built and before the prune pass (`apply_names`):

* a global named like another global is a second block over the same record (same address, count and stride, other members): its members move into the
  first one's struct (`rank_weights`, `stunt_stats`, `circuit_schedule`);
* a type named like another type must have the same layout and merges into it (`cmd_t` into `MacroCommand`); anything else is an error;
* a global renamed from `<old>` whose struct is `<old>_t` renames the struct `<new>_t` unless the table renames it;
* every new name is checked against the C and game identifiers (macros, functions, typedefs), against the other names of its struct and of the globals.

The prune pass still reads `tools/native/prune_used.tsv`, made from the names in `types.h` (`placeholder_refs.py`, `naming_worklist.py`); it finds a name
under the name it has now and under the one it had before.

## Rewriting the sources

```sh
python3 tools/native/placeholder_refs.py --out REFS.json     # with the types.h from before the rename: file, line, column of every use
python3 tools/native/names_rewrite.py --refs REFS.json --old-types OLD_types.h
python3 tools/native/names_rewrite.py --only-alias           # typedefs and macros that were already the name
python3 tools/native/names_rewrite.py --only-comments --refs REFS.json --old-types OLD_types.h
```

The use table comes from libclang, so a member `unk_14` of one struct is renamed and the `unk_14` of another is not. A use inside a macro is recorded at the
place the macro is used: the pass finds the macro body and renames the name there. Comments, and `<global>[i].<member>` in comments, follow.

New placeholders: a name that code starts to use appears in `naming_worklist.tsv` (`placeholder_refs.py` + `naming_worklist.py`); give it a row in a new lane file
or in `extra.tsv`, run `names_merge.py` and `gen_native.py`, and rewrite the uses.
