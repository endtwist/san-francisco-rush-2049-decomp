# Hand-made base cases for B3 functions the 22 sessions do not exercise (or exercise too little)

Each `synthN.py` writes DCC1 records (the format of `tools/native/record_calls.py`: arguments, return value, every touched word with
its entry and exit value, the calls the function makes with what they changed) into `$SYNTH_OUT` (default `cases/synth`), so that
`tools/native/diffcheck --cases <dir>` replays them and `--perturb` varies them. Nothing here is ROM data: the words are made up.

- `synth.py`: synth_mcmd_set_flag_40000, synth_mcmd_untrap_event, synth_var_get, synth_var_set, vid_list_find, voice_free_list_init,
  records_remove_owner, gate_node_cross_find (no session calls them)
- `synth2.py`: voiceKill (no session calls it); `synth3.py`: effect_node_texture_anim_step (no session calls it)
- `synth5.py`: boundary data for functions whose mutants survived the recorded cases: synth_mcmd_vibrato, synth_portamento_apply,
  voiceSetPriority, snd_cmd_alloc, res_palette_find, car_part_texture_set, gate_table_load

Every base case was checked against the unconverted ports first (`diffcheck --tree <copy of game/ at the merge base with main>`, no
`--state`: the identity harness runs the reference); the exit values come from small models of the C. The native code is then checked
against the same cases and against the perturbed variants the reference computes (`--perturb 24 --ref-tree <that copy>`).
