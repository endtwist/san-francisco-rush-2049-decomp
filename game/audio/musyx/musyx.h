/*
 * musyx.h -- the functions of the MusyX sound engine (game/audio/musyx), declared once.
 *
 * One prototype per function, grouped by subsystem; the name prefixes are those of the MusyX API (snd*, synth*, seq*, hw*, ...).
 */
#ifndef MUSYX_H
#define MUSYX_H
#include "native/types.h"
#include "native/nat_seq.h"

/* ---- sound data registries (data*) ---- */
s32 pp_dataAddSampleReference(u16 id, u8 *records);
const u8 * pp_dataGetCurve(u16 key);
u8 * pp_dataGetFX(u16 key);
const u8 * pp_dataGetKeymap(u16 key);
const u8 * pp_dataGetLayer(u16 key, u16 *auxiliary);
u8 * pp_dataGetMacro(u16 key);
s32 pp_dataGetSample(u16 identifier, SampleInfo *sample);
void pp_dataInit(void);
void pp_dataInitStack(void);
s32 pp_dataInsertCurve(u16 id, const u8 *payload);
s32 pp_dataInsertFX(u16 id, u8 *descriptors, u16 count);
s32 pp_dataInsertKeymap(u16 id, const u8 *payload);
s32 pp_dataInsertLayer(u16 id, const u8 *payload, u16 parameter);
s32 pp_dataInsertMacro(u16 id, const u8 *payload);
s32 pp_dataInsertSDir(u8 *records, u32 base);
s32 pp_dataRemoveCurve(u16 id);
s32 pp_dataRemoveFX(u16 id);
s32 pp_dataRemoveKeymap(u16 id);
s32 pp_dataRemoveLayer(u16 id);
s32 pp_dataRemoveMacro(u16 id);
s32 pp_dataRemoveSDir(u8 *records);
s32 pp_dataRemoveSampleReference(u16 id);

/* ---- hardware layer (hw*) ---- */
void pp_hwBreak(s32 index);
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
void pp_hwExit(void);
u32 pp_hwFrq2Pitch(u32 rate);
u32 pp_hwGetPos(s32 index);
s32 pp_hwGlobalActivity(void);
void pp_hwIRQEnterCritical(void);
void pp_hwIRQLeaveCritical(void);
s32 pp_hwInit(u32 *frequency, u16 count, u16 size, u32 flags);
void pp_hwInitSamplePlayback(u32 index, const SampleInfo *sample, u8 reset);
u8 pp_hwIsActive(s32 index);
void pp_hwKeyOff(s32 index);
void pp_hwSetADSR(s32 index, const u16 *data);
void pp_hwSetPitch(s32 index, u16 rate);
void pp_hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux);
void pp_hwStart(u32 index);
u32 pp_hwTransAddr(u32 address);
void pp_hw_ai_halt(void);
void pp_hw_ai_init(u32 *frequency);
void pp_hw_ai_set_frequency(u32 *frequency);
void pp_hw_ai_thread(void *argument);
void pp_hw_codebook_cache_age(void);
void pp_hw_codebook_cache_free(void);
void *mx_free_records(void *records);   /* hw_codebook_cache_free.c: frees a record array's block; the pointer word keeps its address */
void pp_hw_codebook_cache_init(s32 count);
u32 pp_hw_codebook_fetch(u32 id);
void pp_hw_delay_alloc(u32 rate, u16 duration);
void pp_hw_delay_exit(void);
void pp_hw_delay_release(void);
void pp_hw_dma_exit(void);
void pp_hw_dma_init(u16 count, u32 frequency, u8 mode);
void pp_hw_dma_list_reset(void);
void pp_hw_dma_list_start(void);
void pp_hw_dma_wait(void);
void pp_hw_env_attack(AudioState *audio);
void pp_hw_env_release(AudioState *audio);
void pp_hw_env_update(AudioState *audio, u16 samples, u8 *active);
u8 pp_hw_flags_to_mode(u32 flags);
void pp_hw_frame_begin(void);
void pp_hw_frame_callback_install(void);
void pp_hw_frame_callback_remove(void);
void pp_hw_init_common(const u32 *frequency, u16 count, u16 size, u8 mode);
void pp_hw_lock_init(void);
s32 pp_hw_reinit(u32 *frequency, u16 count, u16 size, u32 flags);
void pp_hw_sample_cache_free(void);
void pp_hw_sample_cache_init(u16 count);
void pp_hw_sample_cache_resolve(AudioPieces *out, u32 a1, u32 a2, u32 tag);
SampleCacheLine * pp_hw_sample_cache_take_line(u32 tag);
void pp_hw_stream_loop_pad(u32 buffer, u32 samples);
void pp_hw_subframe_build(u32 output, u16 samples);
s32 pp_hw_subframe_process(u16 index, u16 count);
void pp_hw_task_submit(const AudioBlock *commands, u16 count);
void pp_hw_task_submit_frame(void);
void pp_hw_task_wait(void);
void pp_hw_voice_activate(u16 index);
void pp_hw_voice_advance(AudioState *audio, u16 samples);
void pp_hw_voice_build_sfd(AudioState *voice, u32 unused, u32 bit_index);
void pp_hw_voice_hold_clear(s32 index);
void pp_hw_voice_positions_latch(void);
void pp_hw_voice_quick_release(s32 index, u8 release);
void pp_hw_voice_reset(u16 index, u16 flags);
void pp_hw_voices_alloc(u16 count, u32 frequency);
void pp_hw_voices_free(void);
void pp_hw_volume_calc(u16 *left, u16 *right, u32 volume, u32 pan, u32 span, u16 *span_output, u32 aux, u16 *aux_output);

/* ---- MIDI controller inputs (inp*) ---- */
void pp_inpFXCopyCtrl(u8 controller, VoiceState *destination, VoiceState *source);
u16 pp_inpGetDoppler(VoiceState *voice);
u16 pp_inpGetExCtrl(const VoiceState *voice, u8 controller);
u16 pp_inpGetMidiCtrl(u8 controller, u8 channel, u8 set);
u8 pp_inpGetMidiLastNote(u8 channel, u8 set);
u16 pp_inpGetModulation(VoiceState *voice);
u16 pp_inpGetPanning(VoiceState *voice);
u16 pp_inpGetPedal(VoiceState *voice);
u16 pp_inpGetPitchBend(VoiceState *voice);
u16 pp_inpGetPortamento(VoiceState *voice);
u16 pp_inpGetReverb(VoiceState *voice);
u16 pp_inpGetSurPanning(VoiceState *voice);
u16 pp_inpGetVolume(VoiceState *voice);
void pp_inpInit(VoiceState *voice);
void pp_inpResetMidiCtrl(u8 channel, u8 set);
void pp_inpSetExCtrl(const VoiceState *voice, u8 controller, s16 value);
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);
void pp_inpSetMidiCtrl14(u8 controller, u8 channel, u8 set, u16 value);
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);
u8 pp_inpTranslateExCtrl(u8 controller);

/* ---- SoundMacro interpreter (mac*) ---- */
void pp_macHandle(VoiceState *v);
s32 pp_macSetExternalKeyoff(u32 id);
u32 pp_macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group);

/* ---- 3D sound (s3d*, sndAddEmitter ...) ---- */
void pp_s3dHandle(void);
void pp_s3dInit(void);
u16 pp_s3d_clamp_14bit(u32 value);
u8 pp_s3d_clamp_7bit(u8 value);
void pp_s3d_emitter_calc(const Emitter *e, f32 *vol, f32 *dop, f32 *px, f32 *py, f32 *pz);
void pp_s3d_emitter_shutdown(Emitter *state);
void pp_s3d_emitters_remove_all(void);
void pp_s3d_emitters_start(void);
void pp_s3d_fx_params_set(Emitter *em, f32 vol, f32 xPan, f32 yPan, f32 zPan, f32 doppler);
void pp_s3d_running_emitter_add(Emitter *object, f32 distance);
void pp_s3d_start_lists_clear(void);
s32 pp_s3d_starting_emitter_add(Emitter *object, f32 distance, f32 first, f32 second, f32 third, f32 fourth);

/* ---- vector helpers (sal*) ---- */
void pp_salApplyMatrix(const f32 *mat, const f32 *in, f32 *out);
f32 pp_salNormalizeVector(f32 *vec);

/* ---- sequencer (seq*) ---- */
void pp_seqContinue(u32 identifier);
void pp_seqCrossFade(const SequenceRequest *state, u32 *result, u8 unlocked);
u32 pp_seqGetPrivateId(u32 identifier);
void pp_seqHandle(void);
void pp_seqInit(void);
void pp_seqKillAllInstances(void);
void pp_seqMute(u32 identifier, u32 first, u32 second);
void pp_seqPause(u32 identifier);
s32 pp_seqPlaySong(u16 id, u16 program_id, const u8 *stream, const SequenceOptions *options, u8 unlocked);
void pp_seqSpeed(u32 identifier, u16 value);
u32 pp_seqStartPlay(const u8 *bank_a, const u8 *bank_b, const u8 *program, const u8 *data, const SequenceOptions *options);
void pp_seqStop(u32 identifier);
void pp_seqVolume(u8 channel, u16 duration, u32 identifier, u8 flags);
void pp_seq_channel_ctrl130_set(u8 channel, u8 value);
void pp_seq_channel_volume_set(u8 channel, u8 value);
void pp_seq_id_counter_reset(void);
void pp_seq_keyoff_note_free(SequenceNode *node);
void pp_seq_keyoff_notes_reap(void);
void pp_seq_master_time_advance(void);
void pp_seq_modwheel_stream_handle(void);
SequenceNode * pp_seq_note_alloc(void);
void pp_seq_note_free(SequenceNode *node);
s32 pp_seq_note_keyoffs_handle(void);
void pp_seq_note_pool_init(void);
void pp_seq_note_to_keyoff(SequenceNode *node);
void pp_seq_notes_kill(SequenceContext *context);
void pp_seq_notes_release(SequenceContext *state);
u8 pp_seq_pattern_list_handle(void);
void pp_seq_pitchbend_stream_handle(void);
void pp_seq_program_change(SequenceContext *context, u8 program, u8 channel);
void pp_seq_program_map_build(u8 *map, const u8 *record);
u32 pp_seq_public_id_new(u32 slot);
void pp_seq_tempo_track_handle(void);
void pp_seq_tempo_track_restart(u32 value);
void pp_seq_tick_rate_update(void);
u8 pp_seq_track_events_handle(void);
void pp_seq_track_time_advance(void);

/* ---- sound API (snd*) ---- */
u32 pp_sndConvert2Ms(u32 time);
void pp_sndConvertMs(u32 *time);
void pp_sndConvertTicks(u32 *value, VoiceState *state);
u32 pp_sndFXCheck(u32 value);
s32 pp_sndFXKeyOff(u32 identifier);
s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value);
u32 pp_sndGetPitch(u8 note, u32 encoded_value);
s32 pp_sndInit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);
u8 pp_sndIsIdle(void);
void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second);
u16 pp_sndPitchUpOne(u16 value);
s32 pp_sndPopGroup(void);
s32 pp_sndPushGroup(const u8 *groups, u16 identifier, u32 address, const u8 *records, const u8 *resources);
void pp_sndQuit(void);
u16 pp_sndRand(void);
s32 pp_sndRemoveEmitter(Emitter *state);
void pp_sndSeqContinue(u32 identifier);
void pp_sndSeqMute(u32 identifier, u32 first, u32 second);
s32 pp_sndSeqPlayEx(u16 group, u16 item, const u8 *stream, const SequenceOptions *options);
void pp_sndSeqSpeed(u32 identifier, u16 value);
void pp_sndSeqStop(u32 identifier);
void pp_sndSeqVolume(u8 value, u16 duration, u32 identifier, u8 mode);
void pp_sndSilence(void);
s16 pp_sndSin(u16 phase);
void pp_sndVolume(u8 channel, u16 duration, u8 mode);
void pp_snd_audio_frame(void);
s32 pp_snd_fx_doppler(u32 identifier, u16 value);
s32 pp_snd_fx_panning(u32 identifier, u8 value);
s32 pp_snd_fx_surround_pan(u32 identifier, u8 value);
s32 pp_snd_fx_volume(u32 identifier, u8 value);
void pp_snd_group_insert_curves(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_fx(u16 id, const u8 *data);
void pp_snd_group_insert_keymaps(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_layers(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_macros(const u8 *ids, const u8 *resources);
void pp_snd_group_insert_sdir(const u8 *ids, u32 address, const u8 *records);
void pp_snd_group_remove_curves(const u8 *ids);
void pp_snd_group_remove_fx(u16 id);
void pp_snd_group_remove_keymaps(const u8 *ids);
void pp_snd_group_remove_layers(const u8 *ids);
void pp_snd_group_remove_macros(const u8 *ids);
void pp_snd_group_remove_sdir(const u8 *ids);
s32 pp_snd_init_engine(u32 frequency);
const u8 * pp_snd_pool_find(u16 id, const u8 *entry);
const u8 * pp_snd_pool_find_curve(u16 id, const u8 *resource);
const u8 * pp_snd_pool_find_keymap(u16 id, const u8 *resource);
const u8 * pp_snd_pool_find_layer(u16 id, const u8 *resource);
const u8 * pp_snd_pool_find_macro(u16 id, const u8 *resource);
void pp_snd_pre_nmi(void);
s32 pp_snd_reinit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);
void pp_snd_set_hooks(const u32 *callbacks);
void pp_snd_set_mono(u8 value);

/* ---- streaming samples (stream*) ---- */
void pp_streamHandle(void);
void pp_streamInit(void);
void pp_stream_buffers_flush(void);

/* ---- synth (synth*) ---- */
u32 pp_synthFXStart(u16 identifier, u8 first, u8 second);
u32 pp_synthGetTicksPerSecond(VoiceState *state);
void pp_synthInit(u32 configuration);
void pp_synthInitPortamento(VoiceState *state);
s32 pp_synthIsFadeOutActive(u8 index);
void pp_synthKillAllVoices(u8 preserve_external);
s32 pp_synthSendKeyOff(u32 key);
void pp_synthSetBpm(u32 value, u8 index);
void pp_synthSetMusicVolumeType(u8 channel, u8 value);
u32 pp_synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset);
void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);
void pp_synth_fx_ctrls_copy(VoiceState *destination, VoiceState *source);
s32 pp_synth_fx_set_doppler(u32 identifier, u16 value);
s32 pp_synth_fx_set_pan(u32 identifier, u8 value);
s32 pp_synth_fx_set_span(u32 identifier, u8 value);
s32 pp_synth_fx_set_volume(u32 identifier, u8 value);
u16 pp_synth_input_eval(VoiceState *voice, const ControlInput *input);
void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u32 pp_synth_key_to_pitch(VoiceState *state, u32 key);
u32 pp_synth_layer_start(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group);
u32 pp_synth_legato_retrigger(u8 key, u8 channel, u8 set);
u32 pp_synth_legato_try(u8 key, u8 channel, u8 set);
u8 pp_synth_mcmd_add_age_count(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_add_note(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_add_priority(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_age_cnt_speed(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_age_cnt_vel(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_doppler_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_envelope(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_fade_in(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_goto(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_if_compare(VoiceState *voice, MacroCommand *command, u8 comparison);
u8 pp_synth_mcmd_key_off(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_last_note(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_loop(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_modwheel_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_pan_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_panning(VoiceState *voice, MacroCommand *command);
u8 pp_synth_mcmd_pedal_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_piano_pan(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_pitch_sweep(VoiceState *state, MacroCommand *command, s32 index);
u8 pp_synth_mcmd_pitch_wheel_range(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_pitchwheel_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_play_macro(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_porta_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_portamento(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_random_note(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_reverb_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_scale_volume(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_send_flag(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_send_keyoff(VoiceState *voice, MacroCommand *command);
u8 pp_synth_mcmd_set_adsr(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_set_age_count(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_set_flag_bit18(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_set_note(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_set_pitch(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_set_priority(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_set_reverb(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_set_var(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_setup_lfo(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_span_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_split_key(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_split_mod(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_split_rnd(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_split_vel(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_start_sample(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_stop(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_stop_sample(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_trap_event(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_untrap_event(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_var_calc(VoiceState *voice, MacroCommand *command, u8 operation);
u8 pp_synth_mcmd_vibrato(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_vol_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_wait(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_wait_ms(VoiceState *state, MacroCommand *command);
u8 pp_synth_porta_flag_get(u8 channel, u8 set);
void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value);
u32 pp_synth_portamento_apply(VoiceState *state, u32 target);
void pp_synth_update(void);
s16 pp_synth_var_get(VoiceState *voice, u8 isController, u8 index);
void pp_synth_var_set(VoiceState *voice, u8 isController, u8 index, s16 value);
void pp_synth_voices_update(void);
u32 pp_synth_volume_curve(u32 volume, u16 curve);
u8 pp_synth_volume_ramp_start(VoiceState *state, MacroCommand *command, u32 start);

/* ---- public voice ids (vid*) ---- */
s32 pp_vidGetInternalId(u32 key);
void pp_vidInit(void);
u32 pp_vidMakeNew(VoiceState *state);
void pp_vidRemoveVoiceReferences(VoiceState *state);
VidNode * pp_vid_list_find(u32 key);
u32 pp_vid_next_id(void);

/* ---- voices (voice*) ---- */
s32 pp_voiceAllocate(u32 a0, u32 a1, u32 a2, u32 a3);
void pp_voiceFree(VoiceState *state);
void pp_voiceInit(void);
void pp_voiceInitLastStarted(void);
void pp_voiceInitPrioSort(void);
s32 pp_voiceIsLastStarted(VoiceState *voice);
void pp_voiceKill(VoiceState *state);
s32 pp_voiceKillSound(u32 key);
void pp_voiceRemovePriority(VoiceState *state);
void pp_voiceSetLastStarted(VoiceState *voice);
void pp_voiceSetPriority(VoiceState *state, u8 channel);
void pp_voice_free_list_init(void);

/* ---- other ---- */
f64 pp_f64_trunc_u32(f64 value);

#endif
