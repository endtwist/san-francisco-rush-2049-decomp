/*
 * macHandle — MusyX: runs the SoundMacro interpreter for one voice.
 *
 * Called once per voice per tick with the 416-byte voice state `v`. A
 * pending start or stop request (flag bits 1 and 2 of offset 0x24) is
 * handled first: a stop frees the voice, a start loads the voice's default
 * controllers (inpInit), volume, pan, key and last-note state and clears the
 * working fields. A pending trap jump (offset 0x20) is taken if the voice
 * has been keyed off. If the voice is not waiting, up to 32 commands are
 * fetched per call from the program counter (8 bytes each), dispatched on
 * the low 7 bits of the first word to the synth_mcmd_* handlers, and the
 * slice ends early when a handler returns non-zero. A waiting voice only
 * advances its clock (offset 0xA4, by the ticks per frame at 0x8004BE90);
 * the wait ends when the deadline (offset 0x9C) is reached, on key-off for a
 * wait-for-key-off, or when the hardware voice goes inactive for a
 * wait-for-sample-end; a deadline of 0xFFFFFFFF waits forever.
 *
 * Native: the voice state is a VoiceState, the current command the global cmd (cmd_t, a shared copy of the command being run), the
 * counters globals of the model. The handlers are the synth_mcmd_* functions; each is called with the addresses of the voice state and of the
 * command.
 *
 * ROM: 0x80023E9C (2796 bytes)
 * dc-direct: 0x800223D0=audio/musyx/synth_mcmd_add_age_count.c, 0x80022678=audio/musyx/synth_mcmd_add_note.c, 0x80022514=audio/musyx/synth_mcmd_add_priority.c, 0x8002245C=audio/musyx/synth_mcmd_age_cnt_speed.c, 0x800224B0=audio/musyx/synth_mcmd_age_cnt_vel.c, 0x80023978=audio/musyx/synth_mcmd_doppler_select.c, 0x80021BC0=audio/musyx/synth_mcmd_end.c, 0x80023520=audio/musyx/synth_mcmd_envelope.c, 0x80023544=audio/musyx/synth_mcmd_fade_in.c, 0x80021E74=audio/musyx/synth_mcmd_goto.c, 0x80023DB8=audio/musyx/synth_mcmd_if_compare.c, 0x80022A78=audio/musyx/synth_mcmd_key_off.c, 0x8002279C=audio/musyx/synth_mcmd_last_note.c, 0x80021F84=audio/musyx/synth_mcmd_loop.c, 0x8002389C=audio/musyx/synth_mcmd_modwheel_select.c, 0x80023844=audio/musyx/synth_mcmd_pan_select.c, 0x800230B0=audio/musyx/synth_mcmd_panning.c, 0x800238C8=audio/musyx/synth_mcmd_pedal_select.c, 0x80023190=audio/musyx/synth_mcmd_piano_pan.c, 0x8002300C=audio/musyx/synth_mcmd_pitch_sweep.c, 0x800225DC=audio/musyx/synth_mcmd_pitch_wheel_range.c, 0x80023870=audio/musyx/synth_mcmd_pitchwheel_select.c, 0x80022160=audio/musyx/synth_mcmd_play_macro.c, 0x800238F4=audio/musyx/synth_mcmd_porta_select.c, 0x800239A4=audio/musyx/synth_mcmd_portamento.c, 0x80023564=audio/musyx/synth_mcmd_random_note.c, 0x80023920=audio/musyx/synth_mcmd_reverb_select.c, 0x800232A4=audio/musyx/synth_mcmd_scale_volume.c, 0x800225AC=audio/musyx/synth_mcmd_send_flag.c, 0x80022324=audio/musyx/synth_mcmd_send_keyoff.c, 0x80022F24=audio/musyx/synth_mcmd_set_adsr.c, 0x8002243C=audio/musyx/synth_mcmd_set_age_count.c, 0x80023710=audio/musyx/synth_mcmd_set_flag_40000.c, 0x800225FC=audio/musyx/synth_mcmd_set_note.c, 0x80022CD4=audio/musyx/synth_mcmd_set_pitch.c, 0x80022580=audio/musyx/synth_mcmd_set_priority.c, 0x80023734=audio/musyx/synth_mcmd_set_reverb.c, 0x80023D70=audio/musyx/synth_mcmd_set_var.c, 0x80022C58=audio/musyx/synth_mcmd_setup_lfo.c, 0x8002394C=audio/musyx/synth_mcmd_span_select.c, 0x80021C58=audio/musyx/synth_mcmd_split_key.c, 0x80021D5C=audio/musyx/synth_mcmd_split_mod.c, 0x80021DF8=audio/musyx/synth_mcmd_split_rnd.c, 0x80021CDC=audio/musyx/synth_mcmd_split_vel.c, 0x80022874=audio/musyx/synth_mcmd_start_sample.c, 0x80021BC0=audio/musyx/synth_mcmd_stop.c, 0x80022A40=audio/musyx/synth_mcmd_stop_sample.c, 0x80021F08=audio/musyx/synth_mcmd_trap_event.c, 0x80021F68=audio/musyx/synth_mcmd_untrap_event.c, 0x80023BDC=audio/musyx/synth_mcmd_var_calc.c, 0x80022A98=audio/musyx/synth_mcmd_vibrato.c, 0x80023818=audio/musyx/synth_mcmd_vol_select.c, 0x8002193C=audio/musyx/synth_mcmd_wait.c, 0x80021B9C=audio/musyx/synth_mcmd_wait_ms.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hwBreak(s32 index);
void pp_voiceFree(VoiceState *state);
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);
u8 pp_inpGetMidiLastNote(u8 channel, u8 set);
void pp_inpInit(VoiceState *voice);
void pp_voiceSetLastStarted(VoiceState *voice);
u8 pp_hwIsActive(s32 index);

void pp_macHandle(VoiceState *v);

/* the command handlers: native functions of their own files, called directly */
u8 pp_synth_mcmd_add_age_count(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_add_note(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_add_priority(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_age_cnt_speed(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_age_cnt_vel(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_doppler_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_end(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_envelope(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_fade_in(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_goto(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_if_compare(VoiceState *voice, MacroCommand *command, u8 comparison);
u8 pp_synth_mcmd_key_off(VoiceState *state, cmd_t *command);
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
u8 pp_synth_mcmd_random_note(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_reverb_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_scale_volume(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_send_flag(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_send_keyoff(VoiceState *voice, MacroCommand *command);
u8 pp_synth_mcmd_set_adsr(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_set_age_count(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_set_flag_40000(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_set_note(VoiceState *state, cmd_t *command);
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
u8 pp_synth_mcmd_start_sample(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_stop(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_stop_sample(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_trap_event(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_untrap_event(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_var_calc(VoiceState *voice, MacroCommand *command, u8 operation);
u8 pp_synth_mcmd_vibrato(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_vol_select(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_wait(VoiceState *state, cmd_t *command);
u8 pp_synth_mcmd_wait_ms(VoiceState *state, cmd_t *command);

static u32 handler(VoiceState *v, u32 op)
{
    switch (op) {
    case 0x00: return pp_synth_mcmd_end(v, &cmd);
    case 0x01: return pp_synth_mcmd_stop(v, (MacroCommand *)&cmd);
    case 0x02: return pp_synth_mcmd_split_key(v, (MacroCommand *)&cmd);
    case 0x03: return pp_synth_mcmd_split_vel(v, (MacroCommand *)&cmd);
    case 0x04: return pp_synth_mcmd_wait(v, &cmd);
    case 0x05: return pp_synth_mcmd_loop(v, (MacroCommand *)&cmd);
    case 0x06: return pp_synth_mcmd_goto(v, (MacroCommand *)&cmd);
    case 0x07: return pp_synth_mcmd_wait_ms(v, &cmd);
    case 0x08: return pp_synth_mcmd_play_macro(v, (MacroCommand *)&cmd);
    case 0x09: return pp_synth_mcmd_send_keyoff(v, (MacroCommand *)&cmd);
    case 0x0A: return pp_synth_mcmd_split_mod(v, (MacroCommand *)&cmd);
    case 0x0B: return pp_synth_mcmd_piano_pan(v, (MacroCommand *)&cmd);
    case 0x0C: return pp_synth_mcmd_set_adsr(v, &cmd);
    case 0x0D: return pp_synth_mcmd_scale_volume(v, (MacroCommand *)&cmd);
    case 0x0E: return pp_synth_mcmd_panning(v, (MacroCommand *)&cmd);
    case 0x0F: return pp_synth_mcmd_envelope(v, (MacroCommand *)&cmd);
    case 0x10: return pp_synth_mcmd_start_sample(v, &cmd);
    case 0x11: return pp_synth_mcmd_stop_sample(v, &cmd);
    case 0x12: return pp_synth_mcmd_key_off(v, &cmd);
    case 0x13: return pp_synth_mcmd_split_rnd(v, (MacroCommand *)&cmd);
    case 0x14: return pp_synth_mcmd_fade_in(v, (MacroCommand *)&cmd);
    case 0x17: return pp_synth_mcmd_random_note(v, &cmd);
    case 0x18: return pp_synth_mcmd_add_note(v, &cmd);
    case 0x19: return pp_synth_mcmd_set_note(v, &cmd);
    case 0x1A: return pp_synth_mcmd_last_note(v, (MacroCommand *)&cmd);
    case 0x1B: return pp_synth_mcmd_portamento(v, (MacroCommand *)&cmd);
    case 0x1C: return pp_synth_mcmd_vibrato(v, &cmd);
    case 0x1D: return pp_synth_mcmd_pitch_sweep(v, (MacroCommand *)&cmd, 0);
    case 0x1E: return pp_synth_mcmd_pitch_sweep(v, (MacroCommand *)&cmd, 1);
    case 0x1F: return pp_synth_mcmd_set_pitch(v, (MacroCommand *)&cmd);
    case 0x28: return pp_synth_mcmd_trap_event(v, (MacroCommand *)&cmd);
    case 0x29: return pp_synth_mcmd_untrap_event(v, &cmd);
    case 0x30: return pp_synth_mcmd_add_age_count(v, &cmd);
    case 0x31: return pp_synth_mcmd_set_age_count(v, &cmd);
    case 0x32: return pp_synth_mcmd_send_flag(v, (MacroCommand *)&cmd);
    case 0x33: return pp_synth_mcmd_pitch_wheel_range(v, (MacroCommand *)&cmd);
    case 0x34: return pp_synth_mcmd_set_reverb(v, (MacroCommand *)&cmd);
    case 0x35: return pp_synth_mcmd_set_flag_40000(v, &cmd);
    case 0x36: return pp_synth_mcmd_set_priority(v, (MacroCommand *)&cmd);
    case 0x37: return pp_synth_mcmd_add_priority(v, (MacroCommand *)&cmd);
    case 0x38: return pp_synth_mcmd_age_cnt_speed(v, &cmd);
    case 0x39: return pp_synth_mcmd_age_cnt_vel(v, (MacroCommand *)&cmd);
    case 0x40: return pp_synth_mcmd_vol_select(v, (MacroCommand *)&cmd);
    case 0x41: return pp_synth_mcmd_pan_select(v, (MacroCommand *)&cmd);
    case 0x42: return pp_synth_mcmd_pitchwheel_select(v, (MacroCommand *)&cmd);
    case 0x43: return pp_synth_mcmd_modwheel_select(v, (MacroCommand *)&cmd);
    case 0x44: return pp_synth_mcmd_pedal_select(v, (MacroCommand *)&cmd);
    case 0x45: return pp_synth_mcmd_porta_select(v, (MacroCommand *)&cmd);
    case 0x46: return pp_synth_mcmd_reverb_select(v, (MacroCommand *)&cmd);
    case 0x47: return pp_synth_mcmd_span_select(v, (MacroCommand *)&cmd);
    case 0x48: return pp_synth_mcmd_doppler_select(v, (MacroCommand *)&cmd);
    case 0x50: return pp_synth_mcmd_setup_lfo(v, (MacroCommand *)&cmd);
    case 0x60: return pp_synth_mcmd_var_calc(v, (MacroCommand *)&cmd, 0);
    case 0x61: return pp_synth_mcmd_var_calc(v, (MacroCommand *)&cmd, 1);
    case 0x62: return pp_synth_mcmd_var_calc(v, (MacroCommand *)&cmd, 2);
    case 0x63: return pp_synth_mcmd_var_calc(v, (MacroCommand *)&cmd, 3);
    case 0x64: return pp_synth_mcmd_var_calc(v, (MacroCommand *)&cmd, 4);
    case 0x65: return pp_synth_mcmd_set_var(v, (MacroCommand *)&cmd);
    case 0x70: return pp_synth_mcmd_if_compare(v, (MacroCommand *)&cmd, 0);
    case 0x71: return pp_synth_mcmd_if_compare(v, (MacroCommand *)&cmd, 1);
    default:   return 0;                       /* .L80024854: no-op, continue */
    }
}


void pp_macHandle(VoiceState *v)
{
    u32 f = v->flags, t;

    if (f & 3) {
        if (f & 1) {
            v->flags = f & ~1u;
            pp_hwBreak(v->identifier & 0xFF);
            f = v->flags;
        }
        if (f & 0x40) {
            v->flags = 0;
            pp_voiceFree(v);
            return;
        }
        pp_inpInit(v);
        {
            u32 b52 = v->volume52, b53 = v->panning53, b54 = v->channel54;
            u32 b55 = v->channel55, b56 = v->section56, r, v1;
            v->panning38 = b53 << 16;
            v->volume30 = b52 << 16;
            v->originalVolume34 = b52 << 16;
            v->channel = (u8)b54;
            v->set = (u8)b55;
            v->volume_curve = (u8)b56;
            r = pp_inpGetMidiLastNote(b54, b55);
            /* ROM: v1 = (+0x4E << 8) | +0x4F, used only as a byte: the low byte +0x4F */
            v1 = v->base_key & 0xFF;
            v->original_key = (u8)(r == 0xFF ? v1 : r);
            pp_inpSetMidiLastNote(v->channel, v->set, v1);
        }
        pp_voiceSetLastStarted(v);
        t = v->flags;
        v->loop68 = 0;
        v->lfo170 = 0;
        v->lfo17C = 0;
        v->pitch_bend = 0x2000;
        v->glide = 0;
        v->stored90 = 0x64;
        v->bend_range_down = 2;
        v->bend_range_up = 2;
        v->lfo_vj_period_16C = 0;
        v->lfo_1_period = 0;
        v->trap1C = 0;
        v->trap20 = 0;
        v->pitch5C = 0x4000AC44u;
        v->flags = t & 8;
        v->state98 = 0;
        v->depth99 = 0x80;
        v->flag9A = 0;
        v->sweepNumber48[0] = 0;
        v->sweepNumber48[1] = 0;
        v->words40[0] = 0;
        v->words40[1] = 0;
        v->output_level = 0;
        v->output_level_lo = 0;
        v->groupBE = v->groupBF;
        memset(v->variables, 0, sizeof v->variables);
        v->wait_base = 0;
        v->wait_clock = 0;
    }

    /* .L800240AC: pending jump */
    t = v->trap20;
    if (t != 0) {
        f = v->flags;
        if (!(f & 0x40000000u) && (f & 8)) {
            u32 ret = v->trap1C;
            v->current04 = t;
            v->deadline9C = 0;
            v->trap1C = 0;
            v->trap20 = 0;
            v->command00 = ret;
        }
    }

    if (v->deadline9C == 0) {
        /* run macro commands */
        count = 0;
        for (;;) {
            u32 n = (u32)count + 1, pc, op;
            count = (u8)n;
            if ((n & 0xFF) >= 0x21)
                break;
            pc = v->current04;
            cmd.unk_0 = mx_ld_u32(pc);
            cmd.unk_4 = mx_ld_u32(v->current04 + 4);
            v->current04 += 8;
            op = cmd.unk_0 & 0x7F;
            if (op < 0x72 && handler(v, op) != 0)
                break;
        }
        v->wait_clock += ticks_04BE90;
        return;
    }

    /* .L80024880: waiting */
    t = v->wait_clock;
    f = v->flags;
    v->wait_clock = t + ticks_04BE90;
    if ((f & 4) && !(f & 0x40000000u) && (f & 8)) {
        u32 now = v->wait_clock;
        v->flags = f & ~4u;
        f = v->flags;
        v->deadline9C = 0;
        v->wait_base = now;
    }
    if (f & 0x100000u) {
        if (pp_hwIsActive(v->identifier & 0xFF) == 0) {
            u32 fl = v->flags, now = v->wait_clock;
            v->flags = fl & 0xFFEFFFFFu;
            v->deadline9C = 0;
            v->wait_base = now;
        }
    }
    t = v->deadline9C;
    if (t == 0xFFFFFFFFu)
        return;
    if (v->wait_clock < t)
        return;
    v->wait_base = t;
    v->deadline9C = 0;
}

PPRet pp_thunk_macHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_macHandle((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_macHandle = { "macHandle", 0x80023E9Cu, "i", 'v', 32, pp_thunk_macHandle, 'o' };
