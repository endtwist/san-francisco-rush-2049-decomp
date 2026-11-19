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
 * command (the registry call of the original, checked against the recorded call log under the harness).
 *
 * ROM: 0x80023E9C (2796 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_macHandle(VoiceState *v);

static u32 handler(VoiceState *v, u32 op)
{
#define H(addr, nm) return pp_call_i(addr, "ii", nm, 2, pp_ai(nat_map_n64(v)), pp_ai(nat_map_n64(&cmd))) & 0xFF
#define H3(addr, nm, k) return pp_call_i(addr, "iii", nm, 3, pp_ai(nat_map_n64(v)), pp_ai(nat_map_n64(&cmd)), pp_ai(k)) & 0xFF
    switch (op) {
    case 0x00: H(0x80021BC0u, "synth_mcmd_end");
    case 0x01: H(0x80021BF0u, "synth_mcmd_stop");
    case 0x02: H(0x80021C58u, "synth_mcmd_split_key");
    case 0x03: H(0x80021CDCu, "synth_mcmd_split_vel");
    case 0x04: H(0x8002193Cu, "synth_mcmd_wait");
    case 0x05: H(0x80021F84u, "synth_mcmd_loop");
    case 0x06: H(0x80021E74u, "synth_mcmd_goto");
    case 0x07: H(0x80021B9Cu, "synth_mcmd_wait_ms");
    case 0x08: H(0x80022160u, "synth_mcmd_play_macro");
    case 0x09: H(0x80022324u, "synth_mcmd_send_keyoff");
    case 0x0A: H(0x80021D5Cu, "synth_mcmd_split_mod");
    case 0x0B: H(0x80023190u, "synth_mcmd_piano_pan");
    case 0x0C: H(0x80022F24u, "synth_mcmd_set_adsr");
    case 0x0D: H(0x800232A4u, "synth_mcmd_scale_volume");
    case 0x0E: H(0x800230B0u, "synth_mcmd_panning");
    case 0x0F: H(0x80023520u, "synth_mcmd_envelope");
    case 0x10: H(0x80022874u, "synth_mcmd_start_sample");
    case 0x11: H(0x80022A40u, "synth_mcmd_stop_sample");
    case 0x12: H(0x80022A78u, "synth_mcmd_key_off");
    case 0x13: H(0x80021DF8u, "synth_mcmd_split_rnd");
    case 0x14: H(0x80023544u, "synth_mcmd_fade_in");
    case 0x17: H(0x80023564u, "synth_mcmd_random_note");
    case 0x18: H(0x80022678u, "synth_mcmd_add_note");
    case 0x19: H(0x800225FCu, "synth_mcmd_set_note");
    case 0x1A: H(0x8002279Cu, "synth_mcmd_last_note");
    case 0x1B: H(0x800239A4u, "synth_mcmd_portamento");
    case 0x1C: H(0x80022A98u, "synth_mcmd_vibrato");
    case 0x1D: H3(0x8002300Cu, "synth_mcmd_pitch_sweep", 0);
    case 0x1E: H3(0x8002300Cu, "synth_mcmd_pitch_sweep", 1);
    case 0x1F: H(0x80022CD4u, "synth_mcmd_set_pitch");
    case 0x28: H(0x80021F08u, "synth_mcmd_trap_event");
    case 0x29: H(0x80021F68u, "synth_mcmd_untrap_event");
    case 0x30: H(0x800223D0u, "synth_mcmd_add_age_count");
    case 0x31: H(0x8002243Cu, "synth_mcmd_set_age_count");
    case 0x32: H(0x800225ACu, "synth_mcmd_send_flag");
    case 0x33: H(0x800225DCu, "synth_mcmd_pitch_wheel_range");
    case 0x34: H(0x80023734u, "synth_mcmd_set_reverb");
    case 0x35: H(0x80023710u, "synth_mcmd_set_flag_40000");
    case 0x36: H(0x80022580u, "synth_mcmd_set_priority");
    case 0x37: H(0x80022514u, "synth_mcmd_add_priority");
    case 0x38: H(0x8002245Cu, "synth_mcmd_age_cnt_speed");
    case 0x39: H(0x800224B0u, "synth_mcmd_age_cnt_vel");
    case 0x40: H(0x80023818u, "synth_mcmd_vol_select");
    case 0x41: H(0x80023844u, "synth_mcmd_pan_select");
    case 0x42: H(0x80023870u, "synth_mcmd_pitchwheel_select");
    case 0x43: H(0x8002389Cu, "synth_mcmd_modwheel_select");
    case 0x44: H(0x800238C8u, "synth_mcmd_pedal_select");
    case 0x45: H(0x800238F4u, "synth_mcmd_porta_select");
    case 0x46: H(0x80023920u, "synth_mcmd_reverb_select");
    case 0x47: H(0x8002394Cu, "synth_mcmd_span_select");
    case 0x48: H(0x80023978u, "synth_mcmd_doppler_select");
    case 0x50: H(0x80022C58u, "synth_mcmd_setup_lfo");
    case 0x60: H3(0x80023BDCu, "synth_mcmd_var_calc", 0);
    case 0x61: H3(0x80023BDCu, "synth_mcmd_var_calc", 1);
    case 0x62: H3(0x80023BDCu, "synth_mcmd_var_calc", 2);
    case 0x63: H3(0x80023BDCu, "synth_mcmd_var_calc", 3);
    case 0x64: H3(0x80023BDCu, "synth_mcmd_var_calc", 4);
    case 0x65: H(0x80023D70u, "synth_mcmd_set_var");
    case 0x70: H3(0x80023DB8u, "synth_mcmd_if_compare", 0);
    case 0x71: H3(0x80023DB8u, "synth_mcmd_if_compare", 1);
    default:   return 0;                       /* .L80024854: no-op, continue */
    }
#undef H
#undef H3
}


void pp_macHandle(VoiceState *v)
{
    u32 f = v->flags, t, i;

    if (f & 3) {
        if (f & 1) {
            v->flags = f & ~1u;
            hwBreak(v->identifier & 0xFF);
            f = v->flags;
        }
        if (f & 0x40) {
            v->flags = 0;
            voiceFree(nat_map_n64(v));
            return;
        }
        inpInit(nat_map_n64(v));
        {
            u32 b52 = v->volume52, b53 = v->panning53, b54 = v->channel54;
            u32 b55 = v->channel55, b56 = v->section56, r, v1;
            v->panning38 = b53 << 16;
            v->volume30 = b52 << 16;
            v->originalVolume34 = b52 << 16;
            v->channel = (u8)b54;
            v->set = (u8)b55;
            v->volume_curve = (u8)b56;
            r = inpGetMidiLastNote(b54, b55);
            /* ROM: v1 = (+0x4E << 8) | +0x4F, used only as a byte: the low byte +0x4F */
            v1 = v->base_key & 0xFF;
            v->original_key = (u8)(r == 0xFF ? v1 : r);
            inpSetMidiLastNote(v->channel, v->set, v1);
        }
        voiceSetLastStarted(nat_map_n64(v));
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
        for (i = 0; i < 16; i++)
            v->variables[i] = 0;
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
        if (hwIsActive(v->identifier & 0xFF) == 0) {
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
