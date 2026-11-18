# Address audit, slice B: game/audio (including musyx)

Lane S1-audit-b. Rows are in `tools/native/address_audit_b.tsv`; this file has the method, the counts and the rules the conversion lanes follow. Nothing in `game/` was changed.

## Scope and result

- Slice: `game/audio/` (437 production C files, 332 of them in `musyx/`; 7 header files; 27.8k lines). The directory also holds functions that are not audio (car model and scene slots, checkpoints and road data, venue placements, text fonts, heap helpers); they are in scope because the slice is a directory.
- 401 findings (one row per mechanism per function, 1002 source lines) in 230 files. 207 files have no finding (list below).
- Every finding has an explicit native replacement and one of the rules R1 to R19 below.

## Counts

Findings by category (rows / source lines):

| Category | Rows | Lines |
|---|---|---|
| ADDR_VALUE: address used as a value (identity, ordering, key/ID, stored in a non-pointer field, code address as data, stack address escaping) | 129 | 276 |
| PTR_ARITH: pointer arithmetic beyond field access (differences, masks and alignment, stride walks, heap block walks, overlapping copies) | 87 | 278 |
| OOB: access outside the declared record or table (unchecked index, capacity mismatch, null base, overlapping tables) | 50 | 118 |
| PUN: type punning and byte order (BE resource reads, packed command words, f32 bits, narrow reads of wide fields, bulk copies across fields) | 81 | 210 |
| PRIOR: reliance on prior memory contents (never-written reads, boot-image tables, stale stack, heap contents, state coupling) | 24 | 61 |
| DMA_SEG: DMA, cache, segment and overlay interaction (cart addresses, KSEG masks, PI request lists, task records, overlays) | 30 | 59 |
| Total | 401 | 1002 |

Findings by subcategory:

| Category | Subcategory | Rows |
|---|---|---|
| ADDR_VALUE | addr-in-nonptr-field | 13 |
| ADDR_VALUE | code-address-value | 21 |
| ADDR_VALUE | id-encoding | 6 |
| ADDR_VALUE | in-place-relocation | 1 |
| ADDR_VALUE | interior-pointer | 1 |
| ADDR_VALUE | msg-pointer-tag | 13 |
| ADDR_VALUE | ptr-identity | 24 |
| ADDR_VALUE | ptr-in-nonptr-field | 9 |
| ADDR_VALUE | ptr-order | 1 |
| ADDR_VALUE | stack-address-escape | 40 |
| DMA_SEG | cart-address | 6 |
| DMA_SEG | dcache | 5 |
| DMA_SEG | dma-list | 4 |
| DMA_SEG | kseg-strip | 7 |
| DMA_SEG | overlay | 3 |
| DMA_SEG | region-mask | 2 |
| DMA_SEG | task-submit | 3 |
| OOB | bulk-copy-across-fields | 1 |
| OOB | capacity-mismatch | 2 |
| OOB | null-base | 12 |
| OOB | out-of-record | 2 |
| OOB | overlay-aliasing | 3 |
| OOB | stride-walk | 1 |
| OOB | unchecked-index | 29 |
| PRIOR | audio-state-feeds-game | 2 |
| PRIOR | boot-image-table | 7 |
| PRIOR | bss-initial-value | 6 |
| PRIOR | bulk-clear | 1 |
| PRIOR | freed-block-reuse | 1 |
| PRIOR | heap-contents | 4 |
| PRIOR | rng-coupled-to-audio-state | 1 |
| PRIOR | stale-stack-slot | 2 |
| PTR_ARITH | align-mask | 4 |
| PTR_ARITH | field-offset-as-value | 3 |
| PTR_ARITH | heap-block-walk | 10 |
| PTR_ARITH | overlapping-copy | 10 |
| PTR_ARITH | ptr-diff | 3 |
| PTR_ARITH | ptr-order | 12 |
| PTR_ARITH | stride-walk | 45 |
| PUN | be-resource-read | 23 |
| PUN | bulk-copy-across-fields | 6 |
| PUN | byte-order | 3 |
| PUN | byte-order-cmdword | 39 |
| PUN | byte-swap | 1 |
| PUN | f32-bits | 2 |
| PUN | in-place-relocation | 2 |
| PUN | narrow-read-of-wide | 4 |
| PUN | record-union | 1 |

By trace status (function level, see "Evidence"): traced 276, not reached in the 22 sessions 105, host code outside the RDRAM trace 20.

Findings by area: top level of `game/audio` 175 rows in 70 files; `musyx/` 226 rows in 160 files.

Static size of the slice (read from the source, not estimated): 6788 accessor sites (`pp_ld_*`, `pp_st_*`, `LD`, `ST`, `LDR`, `STR`, `LDA`, `STA`): 4626 raw `pp_ld_*`/`pp_st_*` and 2162 typed macros; 344 raw accesses use a constant 0x8xxxxxxx address as the whole address; 241 accessors take an emulated stack slot (`fp`/`_fp` + offset) as base; 39 files declare an emulated frame (`PP_FRAME`, `PP_FRAME_ROM`).

## Method and evidence

1. Static pass over every production file: all accessor sites were extracted and their address expressions classified by shape; each file was then scanned by detectors for masks (`& 0x1FFFFFFF`, `& ~15`, region constants), shifts and packed fields, relational operators between addresses, stack-frame addresses passed to callees, bulk copies (`rom_memcpy`, `pp_copy`, `rom_bzero`, `memcpy`), hard-coded ROM function addresses and `pp_call*`. Every function with a hit, and every list, cache, queue and registry routine, was read in full.
2. Traces: `tools/refactor/data/access_trace.tsv.gz` (per ROM function and RDRAM address: width, read or write, count, sessions of 22) and `site_trace_raw.tsv.gz` (per source site, with the heap allocation behind each address) were joined to the slice. The site trace carries line numbers from the older source, so sites were joined by file and function, not by line.
3. Measured with the traces:
   - 259 of 437 production files were reached in the 22 sessions (251 have per-ROM-entry rows in the access trace); 173 files with a ROM address were not reached; 5 files are host code with no ROM address (`audio_out.c`, `audio_thread.c`, `mixer.c`, `musyx_adpcm.c`, `musyx_data.c`).
   - Heap-resolved accesses of the slice in the site trace: 18,951 accesses were resolved to an allocation (size and offset known); none was past the end of its allocation. 20,577 are globals or stack slots with no allocation. The out-of-record findings below are therefore static, apart from the ones that give their own trace numbers (controller tables, curve table, car sound tables).
   - 75 slice functions read 8127 trace addresses that no traced store covers (boot-image tables, loaded resource data, game data tables); the trace does not see bulk writes (`rom_memcpy`, `pp_copy`, `rom_bzero`, DMA), so an address filled by a bulk write also shows as never written. These rows are inputs, not state, unless a finding says otherwise.
4. "Traced" in a row means: the function containing the finding ran in the 22 sessions (and, where given, what the trace shows at the cited addresses). It does not prove the particular branch ran; where a branch matters the row says so. Files that share one ROM entry (the `seq*` and `s3d*` families, `sndSeq*`) share one attribution.

## Checked and not a finding

- Sound handles (`snd_node_alloc`, `snd_handle_lookup`), voice handles (`(counter << 8) | slot`), sequence identifiers (`index | 0x80000000`), voice identifiers (`macro << 16 | key << 8 | index`) and the sorted voice-id list are generation counters plus table indices. They contain no address. Keep them as index arithmetic (R3).
- The sound manager lists, queues, free lists and the 128-block command pool do not depend on where the blocks sit in memory; they depend on pointer equality and on the order of links, which a native intrusive list keeps (R4).
- `hw_volume_calc`, `sndSin`, `sndGetPitch` and the other table readers use values from the boot image; the arithmetic on those values is not address arithmetic (R12).
- The registries (`dataInsert*`, `dataRemove*`, `dataGet*`) keep sorted arrays of {payload address, id, refcount}; ordering is by id. Capacity checks are present in every insert (one mismatch with the real table size, in the findings).
- `s3d` insertion order is by f32 distance, not by address; ties keep list order.
- `musyx_adpcm.c`, `musyx_data.c`, `rush_lz.c`: byte-wise big-endian parsers over `const u8 *` with explicit shifts; no RDRAM or host-endian dependence. `audio_out.c`: host ring buffer with atomics, no game state.
- `heap_alloc` results in `voices_init` (explicitly cleared), `car_paint_palette_build` (fully overwritten) and the hardware caches (fields written before use) do not depend on allocator contents.

## Findings that need a decision, not just a mechanical conversion

These are the rows where the native build must choose behaviour. Row ids are in the TSV.

- **Audio state reaches the simulation RNG.** car_engine_sound_update draws from the global game RNG (0x8011735C) only when `voice_is_playing` is false. Voice state follows the audio thread and the AI buffer position, so the number of RNG draws per tick can depend on audio progress. The online desync hash and the 16-player plans need audio to stay out of the sim: give audio its own RNG, or base the condition on sim time (R19). Row B029.
- **MusyX LCG seed.** `sndRand` (0x8002CC50) is read before any traced store; the first values come from the boot image. Take the initial value from the first traced read and make it an explicit constant (R13). Row B210.
- **Free lists assumed non-empty.** snd_node_alloc (and the copies in snd_play, snd_start_cmd, voice_play_3d), the voice request functions and snd_listener_add dereference the list head without a test; with an exhausted pool the old code writes to address 0 + offset. Native: test and fail soft (R13). 12 rows, class OOB null-base.
- **Stream buffers need 4 samples of slack.** `hw_stream_loop_pad` writes 8 bytes past the end of every streaming voice buffer. Allocate samples + 4 (R15). Row B142.
- **Controller and portamento tables are packed with no index checks.** The FX controller rows (32 x 134 bytes from 0x80055000) end exactly where the portamento-flag table starts (0x800560C0), and the 8 controller sets end exactly at 0x80055000; the voice index and `set` are never compared with 32 and 8 while the voice pool is 44 states wide. The traces stay inside (last byte 0x800560BF). Typed arrays with asserts (R15). Row B167.
- **Keymap table capacity.** dataInsertKeymap allows 2048 entries but 256 fit before the layer table (R15). Not exercised in the 22 sessions. Row B085.
- **Car sound tables.** The 20-byte table at 0x80140640 is indexed by car slot with no bound and its elements 6 and 7 run into the table at 0x801406C0; traces reach element 6 (R15). Row B053.
- **Sample addressing.** Sample data addresses are a union of RDRAM pointers and cart addresses told apart by their top nibble, and the sample cache, codebook cache and DMA records are all keyed by cart addresses (R10). Rows in hwTransAddr, hwInitSamplePlayback, hw_codebook_fetch, hw_sample_cache_resolve, hw_voice_build_sfd, dataAddSampleReference.
- **Resource blobs patched in place.** Sample directory records (refcount, resolved address), track blobs (pointer written over the section field), font glyph tables and the project/pool/song data are read as big-endian bytes at RDRAM addresses and some are modified. Parse into native structs at load; runtime state goes into separate objects (R7).
- **Command lists for the DSP.** The 2576-byte command blocks and the OSTask are output to the mixer. They can stay a byte buffer like display lists, but their pointer fields (sample cache lines, codebook, output, work and delay buffers) and the header counters that the code reads back are game state and must become host pointers or indices and native counters (R11).

## Rules for conversion lanes

| Rule | What a conversion lane does | Findings |
|---|---|---|
| R1 | Emulated stack frames become real locals. Where a frame slot address is passed to a callee (out parameters, string buffers, small vectors, option records), pass the address of a real local and keep it only for the call, unless the callee stores it (the scheduler client records of the sound and audio threads are the only stores found: make them static objects). Do not keep slot offsets such as `fp + 0x6B`. | 43 |
| R2 | OS message queues carry typed messages (a kind plus a payload or an index), never addresses of records of different types. Do not read a record to learn the type of a message. Message payloads that are command blocks are indices into the SndCmd pool. | 14 |
| R3 | Handles and identifiers stay opaque integers built from a generation and a table index (sound handle, voice handle, sequence identifier, voice identifier). They are never derived from an address and never converted back to one; assert the table size against the index width (256 voices, 8 sequence contexts). | 33 |
| R4 | Intrusive lists, free lists and LRU lists use typed pointers or indices. Only pointer equality is allowed; no ordering of node addresses, no address-range membership tests, no walks that find a node by scanning for its address. | 26 |
| R5 | Audio buffers are owned arrays or per-subsystem allocations; no `heap_find`, no block headers, no pinning by address, no `heap_poison`, no use counts looked up through addresses. The heap module (not this slice) provides its own statistics. | 15 |
| R6 | Function addresses stored as data (thread entries, hook tables, scene-slot callbacks, object-kind callbacks, comparators, `tree_walk` callbacks, frame callbacks) become function pointers or enums in typed tables. Calls by ROM address (`pp_call_*`) become direct calls. | 21 |
| R7 | Resource data (project, pool, sdir, song, macro bodies, track blobs, fonts, palettes) is converted once at load into native structs with host byte order and with its internal offsets resolved to indices or typed pointers. Nothing is patched in place and no runtime counter lives inside a resource. SoundMacro command words are the one exception to convert by word: if the two u32 words per command are byte-swapped at load, the existing shift/mask decoding stays valid; if commands are parsed into named fields, every decoder is rewritten with them (do not mix). | 79 |
| R8 | A narrow read of a wider field (`pp_ld_u8(0x8004BE7B)` of `current_index`, `fp + 0x33` of a stored argument) becomes a cast of the field or argument. | 5 |
| R9 | Floats are floats: no `memcpy` to u32, no integer immediates written to f32 fields (`0xC0000000` is -2.0f), no f32 passed as u32 bits. | 2 |
| R10 | A sample or codebook source is a typed value {bank, byte offset} (or {RAM pointer}); the sample cache and codebook cache are keyed by (sample id, line) and filled with `memcpy` from the bank. No cart addresses, no top-nibble tests, no PI request lists. | 10 |
| R11 | The mixer and DSP interface is a native command structure (`AudioBlock[]`, `AudioVoiceRec[32]`, `AudioTask`) with host pointers or buffer ids; no KSEG masks (`& 0x1FFFFFFF`), no 8 MB wraparound, no 16-byte cursor alignment, no D-cache invalidate or writeback, no AI DMA alignment workaround. Counters the code reads back from the command buffer become native fields. | 24 |
| R12 | Constant tables read from the boot image (sine, pitch, volume and pan curves, DMA sizing constants, the 37-byte string) are extracted into `static const` arrays. Verify the length of each against the trace (the trace lists every address read). | 7 |
| R13 | Never read a slot that this activation has not written, and never rely on the initial contents of a global: initialise explicitly (sound free lists must be tested for empty, the MusyX random seed gets an explicit constant, module-init flags are set in an init function, frame slots that were read stale are initialised to 0). | 20 |
| R14 | Where an address is used to carry information, carry that information directly: an index recovered by pointer subtraction becomes the index the search returns; a key array that is overwritten with node addresses becomes a pair of fields; vector arguments passed as addresses are passed as `const Vec3 *` or by value; pieces of a sample are ordered by byte offset. | 10 |
| R15 | Stride walks and hand-placed tables become typed arrays with their own bounds. Parallel tables with different strides, one table running into the next, `+ 6` group offsets, index bytes used without a bound check and capacity constants that disagree with the layout are separate named arrays with `static_assert` on counts. Registry arrays shift entries with `memmove`. | 72 |
| R16 | Bulk byte copies (`rom_memcpy`, `pp_copy`) of ranges that cover several fields become field-wise copies or struct assignment, so that struct layout does not matter. | 9 |
| R17 | Overlay calls by overlay ROM address (0x8038xxxx, 0x8039xxxx) become direct calls; overlay residency does not exist natively. | 3 |
| R18 | Memory from an allocator is never read before it is written; clear explicitly where the old code relied on the heap (venue pools, delay buffer). | 5 |
| R19 | Audio must not influence simulation state or the simulation RNG: no draws from the game RNG on the basis of voice or sound state, no sim-side object freed from audio state, audio progress decoupled from AI buffer timing. Audio reads sim state, never the reverse (online plan: view independence of the sim hash). | 3 |

## Layout of the TSV

Columns: `id`, `file` (relative to `game/`), `function` (the C function that contains the first line of the group), `line` (first line), `lines` (every line of the mechanism in that function), `category`, `subcategory`, `relies_on` (what the code depends on), `traced_in_22_sessions` (`yes`, `no`, `n/a`), `trace_evidence` (what the trace shows), `native_replacement`, `rule`. When one mechanism spans several functions of a file it is split into one row per function. Line numbers are the lines of the tree at the commit of this lane.

## Files with no finding

207 of 437 production files. The detectors found no mask, region constant, stack address passed to a callee, bulk copy, ROM address, address ordering or hand-computed stride in them. They hold 1467 accessor sites in total, almost all field accesses on typed records and u8 index lists (voice priority lists, the vid list, note lists linked through their own link fields). The larger ones were read (voiceAllocate, macHandle, synthInit, streamHandle, the seq note lists, the s3d lists, hw_env_update, car_model_appearance_set, car_sounds_stop and others); the small wrappers (inpGet*, synth_fx_*, hw_voice_*, snd_pool_find_*) were checked through the detector output, and their bodies were read where the detectors flagged something.

- `audio/` (35): audio_out, blit_controllers_present_update, car_sound_reset, menu_input_sound_leftright, menu_input_sound_updown, music_start_selected, musyx_adpcm, musyx_data, profile_track_option_set, results_menu_close, road_data_load_and_ai_reset, rush_lz, sfx_play, skid_marks_fade, snd_handle_lookup, snd_layer_state_init, snd_master_volume_set, snd_node_requeue_state3, snd_priority_calc, snd_priority_cmp, snd_voice_start, text_center_x, text_right_align_x, ui_box_release, ui_boxes_release_all, validate_and_call, view_frame_quads_free, voice_entity_alloc, voice_is_active, voice_is_playing, voice_playing_check, voice_position_set, voice_release, voice_slot_hook_noop, voices_stop_all
- `audio/musyx/` (172): dataGetCurve, dataGetFX, dataGetKeymap, dataGetLayer, dataInit, dataInitStack, dataInsertFX, dataRemoveSampleReference, data_entry_compare, data_fx_compare, data_layer_compare, data_sdir_compare, f64_trunc_u32, hwDisableIrq, hwEnableIrq, hwExit, hwFrq2Pitch, hwGlobalActivity, hwIRQEnterCritical, hwIRQLeaveCritical, hwInit, hwStart, hw_ai_halt, hw_ai_set_frequency, hw_codebook_cache_age, hw_codebook_cache_free, hw_data_init_noop, hw_delay_exit, hw_delay_release, hw_env_attack, hw_env_release, hw_env_update, hw_flags_to_mode, hw_lock_init, hw_reinit, hw_sample_cache_free, hw_subframe_process, hw_task_submit_frame, hw_voice_advance, hw_voices_free, hw_voices_update_done_noop, inpGetDoppler, inpGetExCtrl, inpGetMidiLastNote, inpGetModulation, inpGetPanning, inpGetPedal, inpGetPitchBend, inpGetPortamento, inpGetReverb, inpGetSurPanning, inpGetVolume, inpSetExCtrl, inpSetMidiCtrl14, inpSetMidiLastNote, inpTranslateExCtrl, macSetExternalKeyoff, s3dExit, s3dInit, s3d_clamp_14bit, s3d_clamp_7bit, s3d_emitter_shutdown, s3d_emitters_remove_all, s3d_fx_params_set, s3d_start_lists_clear, s3d_starting_emitter_add, salApplyMatrix, salNormalizeVector, seqHandle, seqInit, seqPlaySong, seq_id_counter_reset, seq_keyoff_note_free, seq_keyoff_notes_reap, seq_master_time_advance, seq_modwheel_stream_handle, seq_note_alloc, seq_note_free, seq_note_keyoffs_handle, seq_note_pool_init, seq_note_to_keyoff, seq_notes_kill, seq_notes_release, seq_pitchbend_stream_handle, seq_public_id_new, seq_tempo_track_handle, seq_tempo_track_restart, seq_tick_rate_update, seq_track_time_advance, sndConvert2Ms, sndConvertMs, sndConvertTicks, sndFXCheck, sndFXKeyOff, sndFXStartEx, sndIsIdle, sndMasterVolume, sndQuit, sndRemoveEmitter, sndSeqPlayEx, sndSilence, sndVolume, snd_fx_doppler, snd_fx_panning, snd_fx_surround_pan, snd_fx_volume, snd_group_remove_fx, snd_init_engine, snd_macro_id_compare, snd_pre_nmi, snd_set_mono, streamInit, stream_buffers_flush, synthFXStart, synthGetTicksPerSecond, synthInit, synthInitPortamento, synthIsFadeOutActive, synthKillAllVoices, synthSendKeyOff, synthSetBpm, synthSetMusicVolumeType, synthStartSound, synth_fx_ctrls_copy, synth_fx_set_doppler, synth_fx_set_pan, synth_fx_set_span, synth_fx_set_volume, synth_input_eval, synth_key_to_pitch, synth_legato_retrigger, synth_legato_try, synth_mcmd_doppler_select, synth_mcmd_end, synth_mcmd_envelope, synth_mcmd_fade_in, synth_mcmd_key_off, synth_mcmd_modwheel_select, synth_mcmd_pan_select, synth_mcmd_pedal_select, synth_mcmd_pitchwheel_select, synth_mcmd_porta_select, synth_mcmd_reverb_select, synth_mcmd_set_flag_40000, synth_mcmd_span_select, synth_mcmd_stop_sample, synth_mcmd_untrap_event, synth_mcmd_vol_select, synth_porta_flag_get, synth_porta_flag_set, synth_portamento_apply, synth_update, synth_var_get, synth_var_set, synth_volume_curve, synth_volume_ramp_start, vidGetInternalId, vidInit, vid_list_find, vid_next_id, voiceAllocate, voiceFree, voiceInitLastStarted, voiceInitPrioSort, voiceIsLastStarted, voiceKill, voiceKillSound, voiceRemovePriority, voiceResetLastStarted, voiceSetLastStarted, voiceSetPriority, voice_free_list_init

## Limits

- Trace evidence is per function; it cannot separate branches inside a function. Rows say when a branch is known to be reached or not.
- The access trace does not record bulk writes, so "never written" is conservative for addresses filled by `rom_memcpy`, `pp_copy`, `rom_bzero` or DMA.
- Functions that share a ROM entry (`seq*`, `s3d*`, `sndSeq*`) share one attribution in the trace.
- Only the 22 recorded sessions were used. Sound, music and menu code that those sessions do not reach (173 files) is audited statically; every such row says "no".
- The code outside `game/audio` that calls into this slice (heap, scheduler, scene, resource loader) is covered by the other slices; rows here cite their addresses only where this slice depends on them.
