# Direct-call case sets, re-recorded with the fixed recorder

Case dir: `/tmp/native-w5-rerecord/cases` (lane w5-rerecord). The layout is the union's: `<set>/<ADDR>.dcc`, 101 sets, 2350 files. Each set
replaces the union set of the same name in `/tmp/native-merge6/cases_union`.

## Why

Up to c0e67da6a, `pp_cr_direct_enter` called `cr_select` and then `cr_enter` called it again. Every direct call was counted twice, so after
its first call a directly called function never reached a selected count again. Each such function got one record per session, for example
battle_spawn_particle and battle_apply_damage.

## Which sets

These are the union sets recorded with `PP_CALLREC_DIRECT=1`. No other source of the union used it: `new__*` (w3-audio), `native-merge3__*`,
`reg__*`, `cov__*` and the seed and targeted sets are registry-only or hand-built.

| set | sessions | functions | --words | original |
|---|---|---|---|---|
| `dir__<s>` | 44 (`sessions44.txt`) | `dir_fns.txt` (261) | 65536 | /tmp/native-coverage rec4.sh, cases4 |
| `nest__<s>` | 44 | `nest_fns.txt` (165) | 4000000 | rec5.sh, cases5 |
| `glo__attract` | attract | `glo_fns.txt` | 65536 | rec7.sh, cases7 |
| `cv_<s>` | 10 coverage sessions | `cv_fns.txt` (123), then the nested passes `cv_n1/n2/n3/e`; the first pass that has a file wins | 4000000 | /tmp/native-cov2a final_rec.sh, merge_final.py |
| `gfx__ft_mirror_t3` | ft_mirror_t3 | `gfx_fns.txt` (8038B388, 8038B940 kept), `gfx_b_fns.txt` (8039D05C) | 65536 / 2000000 | /tmp/native-cov2b rec.sh |

Each pass repeats the original: `record_calls.py --fresh -j 1`, the default `--max 16` cap per function per session, `PP_CALLREC_DIRECT=1`,
and `PP_CALLREC_MINWORDS` unset. The reference is record_calls.py's default, the merge base c6757b7a8 with this tree's recorder patches.

    sh tools/harvest/slot.sh python3 tools/native/recorder/rerecord/rerecord_direct.py record /tmp/native-w5-rerecord   # one slot, 106 runs, all rc 0
    python3 tools/native/recorder/rerecord/rerecord_direct.py assemble /tmp/native-w5-rerecord /tmp/native-merge6/cases_union
    python3 tools/native/recorder/rerecord/rerecord_direct.py compare  /tmp/native-w5-rerecord /tmp/native-merge6/cases_union > table.tsv

## Assembly

1. Argument order. The union's `dir__*/800B4738.dcc` (profile_track_option_set) were rewritten by direct_argorder.py of the union's build tree.
   That tree's `direct_calls.ARGMAP` has the row `(0x800B4738, 3): [1, 2, 0]`; this tree does not have it. `assemble` applies the same rewrite
   to the new `dir__` records (448 records).
2. Superset. Every record of the old set is in the new file, compared on everything except `seq`, which is the session-wide record number.
   The raw re-recording lacked 137 old records (dir 133, cv 4; `cases/kept_from_union.txt`). They are appended to the new files unchanged. They
   are missing for two reasons:
   - the callers are now recorded up to 16 times instead of once, so some early calls of a function run inside a recorded caller frame. There
     they are the caller's children, not records of their own. This applies to 53 files, such as `dir__ft_arenas_battle/8001729C`, where no
     call outside a recorded frame is left.
   - the old double count made a different call the selected one. For example, `dir__battle/80391490`'s old record is the call whose counter
     word 0x80399AE0 is 0 on entry; the new sampling records the calls with counters 3, 4, 5 and 7.
   - `compare` result: 2117 old files, 0 old records missing.

## Counts

`table.tsv`: function | addr | distinct cases over the whole union | the same with these sets added. 150 functions, 3144 -> 8043 cases, 92
with more cases. 57 functions had exactly one case. 31 of them now have more; 26 have no second call outside a recorded frame in any of these
sessions.
