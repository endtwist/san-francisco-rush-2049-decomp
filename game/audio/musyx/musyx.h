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
s32 dataAddSampleReference(u16 id, u8 *records);
const u8 * dataGetCurve(u16 key);
u8 * dataGetFX(u16 key);
const u8 * dataGetKeymap(u16 key);
const u8 * dataGetLayer(u16 key, u16 *auxiliary);
u8 * dataGetMacro(u16 key);
s32 dataGetSample(u16 identifier, SampleInfo *sample);
void dataInit(void);
void dataInitStack(void);
s32 dataInsertCurve(u16 id, const u8 *payload);
s32 dataInsertFX(u16 id, u8 *descriptors, u16 count);
s32 dataInsertKeymap(u16 id, const u8 *payload);
s32 dataInsertLayer(u16 id, const u8 *payload, u16 parameter);
s32 dataInsertMacro(u16 id, const u8 *payload);
s32 dataInsertSDir(u8 *records, u32 base);
s32 dataRemoveCurve(u16 id);
s32 dataRemoveFX(u16 id);
s32 dataRemoveKeymap(u16 id);
s32 dataRemoveLayer(u16 id);
s32 dataRemoveMacro(u16 id);
s32 dataRemoveSDir(u8 *records);
s32 dataRemoveSampleReference(u16 id);

/* ---- hardware layer (hw*) ---- */
void hwBreak(s32 index);
void hwDisableIrq(void);
void hwEnableIrq(void);
void hwExit(void);
u32 hwFrq2Pitch(u32 rate);
u32 hwGetPos(s32 index);
s32 hwGlobalActivity(void);
void hwIRQEnterCritical(void);
void hwIRQLeaveCritical(void);
s32 hwInit(u32 *frequency, u16 count, u16 size, u32 flags);
void hwInitSamplePlayback(u32 index, const SampleInfo *sample, u8 reset);
u8 hwIsActive(s32 index);
void hwKeyOff(s32 index);
void hwSetADSR(s32 index, const u16 *data);
void hwSetPitch(s32 index, u16 rate);
void hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux);
void hwStart(u32 index);
u32 hwTransAddr(u32 address);
void hw_ai_halt(void);
void hw_ai_init(u32 *frequency);
void hw_ai_set_frequency(u32 *frequency);
void hw_ai_thread(void *argument);
void hw_codebook_cache_age(void);
void hw_codebook_cache_free(void);
void hw_codebook_cache_init(s32 count);
u32 hw_codebook_fetch(u32 id);
void hw_delay_alloc(u32 rate, u16 duration);
void hw_delay_exit(void);
void hw_delay_release(void);
void hw_dma_exit(void);
void hw_dma_init(u16 count, u32 frequency, u8 mode);
void hw_dma_list_reset(void);
void hw_dma_list_start(void);
void hw_dma_wait(void);
void hw_env_attack(AudioState *audio);
void hw_env_release(AudioState *audio);
void hw_env_update(AudioState *audio, u16 samples, u8 *active);
u8 hw_flags_to_mode(u32 flags);
void hw_frame_begin(void);
void hw_frame_callback_install(void);
void hw_frame_callback_remove(void);
void hw_init_common(const u32 *frequency, u16 count, u16 size, u8 mode);
void hw_lock_init(void);
s32 hw_reinit(u32 *frequency, u16 count, u16 size, u32 flags);
void hw_sample_cache_free(void);
void hw_sample_cache_init(u16 count);
void hw_sample_cache_resolve(AudioPieces *out, u32 a1, u32 a2, u32 tag);
SampleCacheLine * hw_sample_cache_take_line(u32 tag);
void hw_stream_loop_pad(u32 buffer, u32 samples);
void hw_subframe_build(u32 output, u16 samples);
s32 hw_subframe_process(u16 index, u16 count);
void hw_task_submit(const AudioBlock *commands, u16 count);
void hw_task_submit_frame(void);
void hw_task_wait(void);
void hw_voice_activate(u16 index);
void hw_voice_advance(AudioState *audio, u16 samples);
void hw_voice_build_sfd(AudioState *voice, u32 unused, u32 bit_index);
void hw_voice_hold_clear(s32 index);
void hw_voice_positions_latch(void);
void hw_voice_quick_release(s32 index, u8 release);
void hw_voice_reset(u16 index, u16 flags);
void hw_voices_alloc(u16 count, u32 frequency);
void hw_voices_free(void);
void hw_volume_calc(u16 *left, u16 *right, u32 volume, u32 pan, u32 span, u16 *span_output, u32 aux, u16 *aux_output);
void *mx_free_records(void *records);   /* hw_codebook_cache_free.c: frees a record array's block; the pointer word keeps its address */

/* ---- MIDI controller inputs (inp*) ---- */
void inpFXCopyCtrl(u8 controller, VoiceState *destination, VoiceState *source);
u16 inpGetDoppler(VoiceState *voice);
u16 inpGetExCtrl(const VoiceState *voice, u8 controller);
u16 inpGetMidiCtrl(u8 controller, u8 channel, u8 set);
u8 inpGetMidiLastNote(u8 channel, u8 set);
u16 inpGetModulation(VoiceState *voice);
u16 inpGetPanning(VoiceState *voice);
u16 inpGetPedal(VoiceState *voice);
u16 inpGetPitchBend(VoiceState *voice);
u16 inpGetPortamento(VoiceState *voice);
u16 inpGetReverb(VoiceState *voice);
u16 inpGetSurPanning(VoiceState *voice);
u16 inpGetVolume(VoiceState *voice);
void inpInit(VoiceState *voice);
void inpResetMidiCtrl(u8 channel, u8 set);
void inpSetExCtrl(const VoiceState *voice, u8 controller, s16 value);
void inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);
void inpSetMidiCtrl14(u8 controller, u8 channel, u8 set, u16 value);
void inpSetMidiLastNote(u8 channel, u8 set, u8 value);
u8 inpTranslateExCtrl(u8 controller);

/* ---- SoundMacro interpreter (mac*) ---- */
void macHandle(VoiceState *v);
s32 macSetExternalKeyoff(u32 id);
u32 macStart(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 start, u8 group);

/* ---- 3D sound (s3d*, sndAddEmitter ...) ---- */
void s3dHandle(void);
void s3dInit(void);
u16 s3d_clamp_14bit(u32 value);
u8 s3d_clamp_7bit(u8 value);
void s3d_emitter_calc(const Emitter *e, f32 *vol, f32 *dop, f32 *px, f32 *py, f32 *pz);
void s3d_emitter_shutdown(Emitter *state);
void s3d_emitters_remove_all(void);
void s3d_emitters_start(void);
void s3d_fx_params_set(Emitter *em, f32 vol, f32 xPan, f32 yPan, f32 zPan, f32 doppler);
void s3d_running_emitter_add(Emitter *object, f32 distance);
void s3d_start_lists_clear(void);
s32 s3d_starting_emitter_add(Emitter *object, f32 distance, f32 first, f32 second, f32 third, f32 fourth);

/* ---- vector helpers (sal*) ---- */
void salApplyMatrix(const f32 *mat, const f32 *in, f32 *out);
f32 salNormalizeVector(f32 *vec);

/* ---- sequencer (seq*) ---- */
void seqContinue(u32 identifier);
void seqCrossFade(const SequenceRequest *state, u32 *result, u8 unlocked);
u32 seqGetPrivateId(u32 identifier);
void seqHandle(void);
void seqInit(void);
void seqKillAllInstances(void);
void seqMute(u32 identifier, u32 first, u32 second);
void seqPause(u32 identifier);
s32 seqPlaySong(u16 id, u16 program_id, const u8 *stream, const SequenceOptions *options, u8 unlocked);
void seqSpeed(u32 identifier, u16 value);
u32 seqStartPlay(const u8 *bank_a, const u8 *bank_b, const u8 *program, const u8 *data, const SequenceOptions *options);
void seqStop(u32 identifier);
void seqVolume(u8 channel, u16 duration, u32 identifier, u8 flags);
void seq_channel_ctrl130_set(u8 channel, u8 value);
void seq_channel_volume_set(u8 channel, u8 value);
void seq_id_counter_reset(void);
void seq_keyoff_note_free(SequenceNode *node);
void seq_keyoff_notes_reap(void);
void seq_master_time_advance(void);
void seq_modwheel_stream_handle(void);
SequenceNode * seq_note_alloc(void);
void seq_note_free(SequenceNode *node);
s32 seq_note_keyoffs_handle(void);
void seq_note_pool_init(void);
void seq_note_to_keyoff(SequenceNode *node);
void seq_notes_kill(SequenceContext *context);
void seq_notes_release(SequenceContext *state);
u8 seq_pattern_list_handle(void);
void seq_pitchbend_stream_handle(void);
void seq_program_change(SequenceContext *context, u8 program, u8 channel);
void seq_program_map_build(u8 *map, const u8 *record);
u32 seq_public_id_new(u32 slot);
void seq_tempo_track_handle(void);
void seq_tempo_track_restart(u32 value);
void seq_tick_rate_update(void);
u8 seq_track_events_handle(void);
void seq_track_time_advance(void);

/* ---- sound API (snd*) ---- */
u32 sndConvert2Ms(u32 time);
void sndConvertMs(u32 *time);
void sndConvertTicks(u32 *value, VoiceState *state);
u32 sndFXCheck(u32 value);
s32 sndFXKeyOff(u32 identifier);
s32 sndFXStartEx(u16 item, u8 channel, u8 value);
u32 sndGetPitch(u8 note, u32 encoded_value);
s32 sndInit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);
u8 sndIsIdle(void);
void sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second);
u16 sndPitchUpOne(u16 value);
s32 sndPopGroup(void);
s32 sndPushGroup(const u8 *groups, u16 identifier, u32 address, const u8 *records, const u8 *resources);
void sndQuit(void);
u16 sndRand(void);
s32 sndRemoveEmitter(Emitter *state);
void sndSeqContinue(u32 identifier);
void sndSeqMute(u32 identifier, u32 first, u32 second);
s32 sndSeqPlayEx(u16 group, u16 item, const u8 *stream, const SequenceOptions *options);
void sndSeqSpeed(u32 identifier, u16 value);
void sndSeqStop(u32 identifier);
void sndSeqVolume(u8 value, u16 duration, u32 identifier, u8 mode);
void sndSilence(void);
s16 sndSin(u16 phase);
void sndVolume(u8 channel, u16 duration, u8 mode);
void snd_audio_frame(void);
s32 snd_fx_doppler(u32 identifier, u16 value);
s32 snd_fx_panning(u32 identifier, u8 value);
s32 snd_fx_surround_pan(u32 identifier, u8 value);
s32 snd_fx_volume(u32 identifier, u8 value);
void snd_group_insert_curves(const u8 *ids, const u8 *resources);
void snd_group_insert_fx(u16 id, const u8 *data);
void snd_group_insert_keymaps(const u8 *ids, const u8 *resources);
void snd_group_insert_layers(const u8 *ids, const u8 *resources);
void snd_group_insert_macros(const u8 *ids, const u8 *resources);
void snd_group_insert_sdir(const u8 *ids, u32 address, const u8 *records);
void snd_group_remove_curves(const u8 *ids);
void snd_group_remove_fx(u16 id);
void snd_group_remove_keymaps(const u8 *ids);
void snd_group_remove_layers(const u8 *ids);
void snd_group_remove_macros(const u8 *ids);
void snd_group_remove_sdir(const u8 *ids);
s32 snd_init_engine(u32 frequency);
const u8 * snd_pool_find(u16 id, const u8 *entry);
const u8 * snd_pool_find_curve(u16 id, const u8 *resource);
const u8 * snd_pool_find_keymap(u16 id, const u8 *resource);
const u8 * snd_pool_find_layer(u16 id, const u8 *resource);
const u8 * snd_pool_find_macro(u16 id, const u8 *resource);
void snd_pre_nmi(void);
s32 snd_reinit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);
void snd_set_hooks(const u32 *callbacks);
void snd_set_mono(u8 value);

/* ---- streaming samples (stream*) ---- */
void streamHandle(void);
void streamInit(void);
void stream_buffers_flush(void);

/* ---- synth (synth*) ---- */
u32 synthFXStart(u16 identifier, u8 first, u8 second);
u32 synthGetTicksPerSecond(VoiceState *state);
void synthInit(u32 configuration);
void synthInitPortamento(VoiceState *state);
s32 synthIsFadeOutActive(u8 index);
void synthKillAllVoices(u8 preserve_external);
s32 synthSendKeyOff(u32 key);
void synthSetBpm(u32 value, u8 index);
void synthSetMusicVolumeType(u8 channel, u8 value);
u32 synthStartSound(u32 packed, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group, s16 priorityOffset);
void synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);
void synth_fx_ctrls_copy(VoiceState *destination, VoiceState *source);
s32 synth_fx_set_doppler(u32 identifier, u16 value);
s32 synth_fx_set_pan(u32 identifier, u8 value);
s32 synth_fx_set_span(u32 identifier, u8 value);
s32 synth_fx_set_volume(u32 identifier, u8 value);
u16 synth_input_eval(VoiceState *voice, const ControlInput *input);
void synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u32 synth_key_to_pitch(VoiceState *state, u32 key);
u32 synth_layer_start(u32 packed, u16 allocation, u8 key, u8 volume, u8 panning, u8 channel, u8 set, u16 offset, u16 section, u8 group);
u32 synth_legato_retrigger(u8 key, u8 channel, u8 set);
u32 synth_legato_try(u8 key, u8 channel, u8 set);
u8 synth_mcmd_add_age_count(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_add_note(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_add_priority(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_age_cnt_speed(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_age_cnt_vel(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_doppler_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_end(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_envelope(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_fade_in(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_goto(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_if_compare(VoiceState *voice, MacroCommand *command, u8 comparison);
u8 synth_mcmd_key_off(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_last_note(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_loop(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_modwheel_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_pan_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_panning(VoiceState *voice, MacroCommand *command);
u8 synth_mcmd_pedal_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_piano_pan(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_pitch_sweep(VoiceState *state, MacroCommand *command, s32 index);
u8 synth_mcmd_pitch_wheel_range(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_pitchwheel_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_play_macro(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_porta_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_portamento(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_random_note(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_reverb_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_scale_volume(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_send_flag(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_send_keyoff(VoiceState *voice, MacroCommand *command);
u8 synth_mcmd_set_adsr(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_set_age_count(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_set_flag_bit18(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_set_note(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_set_pitch(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_set_priority(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_set_reverb(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_set_var(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_setup_lfo(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_span_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_split_key(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_split_mod(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_split_rnd(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_split_vel(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_start_sample(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_stop(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_stop_sample(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_trap_event(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_untrap_event(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_var_calc(VoiceState *voice, MacroCommand *command, u8 operation);
u8 synth_mcmd_vibrato(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_vol_select(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_wait(VoiceState *state, MacroCommand *command);
u8 synth_mcmd_wait_ms(VoiceState *state, MacroCommand *command);
u8 synth_porta_flag_get(u8 channel, u8 set);
void synth_porta_flag_set(u8 channel, u8 set, u8 value);
u32 synth_portamento_apply(VoiceState *state, u32 target);
void synth_update(void);
s16 synth_var_get(VoiceState *voice, u8 isController, u8 index);
void synth_var_set(VoiceState *voice, u8 isController, u8 index, s16 value);
void synth_voices_update(void);
u32 synth_volume_curve(u32 volume, u16 curve);
u8 synth_volume_ramp_start(VoiceState *state, MacroCommand *command, u32 start);

/* ---- public voice ids (vid*) ---- */
s32 vidGetInternalId(u32 key);
void vidInit(void);
u32 vidMakeNew(VoiceState *state);
void vidRemoveVoiceReferences(VoiceState *state);
VidNode * vid_list_find(u32 key);
u32 vid_next_id(void);

/* ---- voices (voice*) ---- */
s32 voiceAllocate(u32 a0, u32 a1, u32 a2, u32 a3);
void voiceFree(VoiceState *state);
void voiceInit(void);
void voiceInitLastStarted(void);
void voiceInitPrioSort(void);
s32 voiceIsLastStarted(VoiceState *voice);
void voiceKill(VoiceState *state);
s32 voiceKillSound(u32 key);
void voiceRemovePriority(VoiceState *state);
void voiceSetLastStarted(VoiceState *voice);
void voiceSetPriority(VoiceState *state, u8 channel);
void voice_free_list_init(void);

/* ---- other ---- */
f64 f64_trunc_u32(f64 value);

#endif
