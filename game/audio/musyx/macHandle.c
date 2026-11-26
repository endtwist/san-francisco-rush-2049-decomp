/*
 * macHandle — MusyX: runs the SoundMacro interpreter for one voice.
 *
 * Called once per voice per tick with the voice state `v`. A
 * pending start or stop request (flag bits 1 and 2 of flags) is
 * handled first: a stop frees the voice, a start loads the voice's default
 * controllers (inpInit), volume, pan, key and last-note state and clears the
 * working fields. A pending trap jump (trap_cursor) is taken if the voice
 * has been keyed off. If the voice is not waiting, up to 32 commands are
 * fetched per call from the program counter (one MacroCommand each), dispatched on
 * the low 7 bits of the first word to the synth_mcmd_* handlers, and the
 * slice ends early when a handler returns non-zero. A waiting voice only
 * advances its clock (by the ticks per frame);
 * the wait ends when the deadline (wait_deadline) is reached, on key-off for a
 * wait-for-key-off, or when the hardware voice goes inactive for a
 * wait-for-sample-end; a deadline of 0xFFFFFFFF waits forever.
 *
 * Native: the voice state is a VoiceState, the current command the global cmd (MacroCommand, a shared copy of the command being run), the
 * counters globals of the model. The handlers are the synth_mcmd_* functions; each is called with the addresses of the voice state and of the
 * command.
 *
 * ROM: 0x80023E9C (2796 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


/* the command handlers: native functions of their own files, called directly */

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
    case 0x35: return pp_synth_mcmd_set_flag_bit18(v, &cmd);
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
            u32 b52 = v->start_volume, b53 = v->start_panning, b54 = v->start_channel;
            u32 b55 = v->midi_set, b56 = v->start_section, r, v1;
            v->panning = b53 << 16;
            v->volume = b52 << 16;
            v->original_volume = b52 << 16;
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
        v->loop_count = 0;
        v->lfo_0_value = 0;
        v->lfo_1_value = 0;
        v->pitch_bend = 0x2000;
        v->glide = 0;
        v->portamento_time = 0x64;
        v->bend_range_down = 2;
        v->bend_range_up = 2;
        v->lfo_0_period = 0;
        v->lfo_1_period = 0;
        v->trap_macro = NULL;
        v->trap_cursor = NULL;
        v->sample_pitch = 0x4000AC44u;
        v->flags = t & 8;
        v->portamento_mode = 0;
        v->reverb_scale = 0x80;
        v->reverb_offset = 0;
        v->sweep_reload[0] = 0;
        v->sweep_reload[1] = 0;
        v->sweep_value[0] = 0;
        v->sweep_value[1] = 0;
        v->output_level = 0;
        v->output_level_lo = 0;
        v->groupBE = v->groupBF;
        memset(v->variables, 0, sizeof v->variables);
        v->wait_base = 0;
        v->wait_clock = 0;
    }

    /* .L800240AC: pending jump */
    if (v->trap_cursor != NULL) {
        f = v->flags;
        if (!(f & 0x40000000u) && (f & 8)) {
            u8 *ret = v->trap_macro;
            v->macro_cursor = v->trap_cursor;
            v->wait_deadline = 0;
            v->trap_macro = NULL;
            v->trap_cursor = NULL;
            v->macro_start = ret;
        }
    }

    if (v->wait_deadline == 0) {
        /* run macro commands */
        count = 0;
        for (;;) {
            u32 n = (u32)count + 1, op;
            const u8 *stream;
            count = (u8)n;
            if ((n & 0xFF) >= 0x21)
                break;
            stream = v->macro_cursor;
            cmd.word0 = stream != NULL ? mxr_be32(stream) : 0;
            cmd.word1 = stream != NULL ? mxr_be32(stream + 4) : 0;
            v->macro_cursor += 8;
            op = cmd.word0 & 0x7F;
            if (op < 0x72 && handler(v, op) != 0)
                break;
        }
        v->wait_clock += synth_frame_ticks;
        return;
    }

    /* .L80024880: waiting */
    t = v->wait_clock;
    f = v->flags;
    v->wait_clock = t + synth_frame_ticks;
    if ((f & 4) && !(f & 0x40000000u) && (f & 8)) {
        u32 now = v->wait_clock;
        v->flags = f & ~4u;
        f = v->flags;
        v->wait_deadline = 0;
        v->wait_base = now;
    }
    if (f & 0x100000u) {
        if (pp_hwIsActive(v->identifier & 0xFF) == 0) {
            u32 fl = v->flags, now = v->wait_clock;
            v->flags = fl & 0xFFEFFFFFu;
            v->wait_deadline = 0;
            v->wait_base = now;
        }
    }
    t = v->wait_deadline;
    if (t == 0xFFFFFFFFu)
        return;
    if (v->wait_clock < t)
        return;
    v->wait_base = t;
    v->wait_deadline = 0;
}
