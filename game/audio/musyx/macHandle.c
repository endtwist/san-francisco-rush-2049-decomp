/* game/audio/musyx/macHandle.c — HAND decompilation (MusyX engine residue).
 *   function : macHandle   ROM addr 0x80023E9C   size 2796
 *   what     : the MusyX SoundMacro interpreter, one voice per call (a0 = voice record).
 *              1. start/stop requests in flags +0x24: bit 0 -> hwBreak(voice id),
 *                 bit 6 -> clear flags and release the voice (voiceFree), else
 *                 (any of bits 0..1) re-initialise the voice from its start parameters
 *                 (+0x52..+0x56), resolve its key group (inpGetMidiLastNote/inpSetMidiLastNote,
 *                 inpInit, voiceSetLastStarted) and reset the per-voice state;
 *              2. a pending jump (+0x20, not when flag bit 30 or not bit 3) loads the
 *                 macro pc +0x04 / return +0x00;
 *              3. not waiting (+0x9C == 0): execute up to 32 eight-byte macro commands:
 *                 copy the command to the shared buffer 0x80056228, pc += 8, dispatch on
 *                 opcode (word0 & 0x7F) through the 0x72-entry table at 0x8002D964 to the
 *                 command handlers (voice, cmd[, sub-op]); a handler returning non-zero
 *                 (u8) ends the slice; unused opcodes (0x15, 0x16, 0x20-0x27, 0x2A-0x2F,
 *                 0x3A-0x3F, 0x49-0x4F, 0x51-0x5F, 0x66-0x6F) and opcodes >= 0x72 are
 *                 no-ops that continue; then time +0xA4 += *0x8004BE90 (frame ticks);
 *              4. waiting: time += ticks; key-off (flag bit 2) and sample-end (bit 20,
 *                 hwIsActive) end the wait; a wait deadline +0x9C (not -1) that the
 *                 time reached ends it (+0xA0 = deadline).
 *   why      : no C candidate anywhere in the matching repo (unmatched; 0 attempts).
 *              Written from the disassembly (SFRush2049-decomp asm/us/nonmatchings/rom/
 *              lib_22300/macHandle.s, read-only) and the jump table read from a real
 *              RDRAM dump (the table itself is code structure here: the switch below).
 *              The voice record's 32-bit fields are accessed with lwl/lwr in the ROM
 *              (packed struct); pp_ld/st_u32 are byte-wise big-endian, so identical.
 */
#include "pp_rt.h"

#define CMD    0x80056228u   /* shared copy of the current 8-byte macro command */
#define COUNT  0x80056200u   /* u8 commands executed in this slice */
#define TICKS  0x8004BE90u   /* u32 ticks per audio frame */

static u32 handler(u32 v, u32 op)
{
#define H(addr, nm) return pp_call_i(addr, "ii", nm, 2, pp_ai(v), pp_ai(CMD)) & 0xFF
#define H3(addr, nm, k) return pp_call_i(addr, "iii", nm, 3, pp_ai(v), pp_ai(CMD), pp_ai(k)) & 0xFF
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

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_macHandle(u32 v)
{
    u32 f = pp_ld_u32(v + 0x24), t, i;

    if (f & 3) {
        if (f & 1) {
            pp_st_u32(v + 0x24, f & ~1u);
            pp_call_v(0x80014AF0u, "i", "hwBreak", 1, pp_ai(pp_ld_u32(v + 0x60) & 0xFF));
            f = pp_ld_u32(v + 0x24);
        }
        if (f & 0x40) {
            pp_st_u32(v + 0x24, 0);
            pp_call_v(0x8001F6ECu, "i", "voiceFree", 1, pp_ai(v));
            return;
        }
        pp_call_v(0x8002106Cu, "i", "inpInit", 1, pp_ai(v));
        {
            u32 b52 = pp_ld_u8(v + 0x52), b53 = pp_ld_u8(v + 0x53), b54 = pp_ld_u8(v + 0x54);
            u32 b55 = pp_ld_u8(v + 0x55), b56 = pp_ld_u8(v + 0x56), r, v1;
            pp_st_u32(v + 0x38, b53 << 16);
            pp_st_u32(v + 0x30, b52 << 16);
            pp_st_u32(v + 0x34, b52 << 16);
            pp_st_u8(v + 0x4A, (u8)b54);
            pp_st_u8(v + 0x4B, (u8)b55);
            pp_st_u8(v + 0x2F, (u8)b56);
            r = pp_call_i(0x80020F98u, "ii", "inpGetMidiLastNote", 2, pp_ai(b54), pp_ai(b55));
            /* ROM: v1 = (+0x4E << 8) | +0x4F, used only as a byte: the low byte +0x4F */
            v1 = pp_ld_u8(v + 0x4F);
            pp_st_u8(v + 0xC1, (u8)(r == 0xFF ? v1 : r));
            pp_call_v(0x80020F4Cu, "iii", "inpSetMidiLastNote", 3,
                      pp_ai(pp_ld_u8(v + 0x4A)), pp_ai(pp_ld_u8(v + 0x4B)), pp_ai(v1));
        }
        pp_call_v(0x800217E4u, "i", "voiceSetLastStarted", 1, pp_ai(v));
        t = pp_ld_u32(v + 0x24);
        pp_st_u8(v + 0x68, 0);
        pp_st_u8(v + 0x170, 0);
        pp_st_u8(v + 0x17C, 0);
        pp_st_u8(v + 0xB8, 0x20);
        pp_st_u32(v + 0x8C, 0);
        pp_st_u32(v + 0x90, 0x64);
        pp_st_u8(v + 0x6A, 2);
        pp_st_u8(v + 0x6B, 2);
        pp_st_u32(v + 0x16C, 0);
        pp_st_u32(v + 0x178, 0);
        pp_st_u32(v + 0x1C, 0);
        pp_st_u32(v + 0x20, 0);
        pp_st_u32(v + 0x5C, 0x4000AC44u);
        pp_st_u32(v + 0x24, t & 8);
        pp_st_u8(v + 0x98, 0);
        pp_st_u8(v + 0x99, 0x80);
        pp_st_u8(v + 0x9A, 0);
        pp_st_u8(v + 0x69, 0);
        pp_st_u8(v + 0x48, 0);
        pp_st_u8(v + 0x49, 0);
        pp_st_u32(v + 0x40, 0);
        pp_st_u32(v + 0x44, 0);
        pp_st_u8(v + 0x171, 0);
        pp_st_u8(v + 0x17D, 0);
        pp_st_u8(v + 0xB9, 0x00);
        pp_st_u8(v + 0xC2, 0);
        pp_st_u8(v + 0xC3, 0);
        pp_st_u8(v + 0xBE, pp_ld_u8(v + 0xBF));
        for (i = 0; i < 16; i++)
            pp_st_u16(v + 0x180 + 2 * i, 0);
        pp_st_u32(v + 0xA0, 0);
        pp_st_u32(v + 0xA4, 0);
    }

    /* .L800240AC: pending jump */
    t = pp_ld_u32(v + 0x20);
    if (t != 0) {
        f = pp_ld_u32(v + 0x24);
        if (!(f & 0x40000000u) && (f & 8)) {
            u32 ret = pp_ld_u32(v + 0x1C);
            pp_st_u32(v + 0x04, t);
            pp_st_u32(v + 0x9C, 0);
            pp_st_u32(v + 0x1C, 0);
            pp_st_u32(v + 0x20, 0);
            pp_st_u32(v + 0x00, ret);
        }
    }

    if (pp_ld_u32(v + 0x9C) == 0) {
        /* run macro commands */
        pp_st_u8(COUNT, 0);
        for (;;) {
            u32 n = (u32)pp_ld_u8(COUNT) + 1, pc, op;
            pp_st_u8(COUNT, (u8)n);
            if ((n & 0xFF) >= 0x21)
                break;
            pc = pp_ld_u32(v + 4);
            pp_st_u32(CMD, pp_ld_u32(pc));
            pp_st_u32(CMD + 4, pp_ld_u32(pp_ld_u32(v + 4) + 4));
            pp_st_u32(v + 4, pp_ld_u32(v + 4) + 8);
            op = pp_ld_u32(CMD) & 0x7F;
            if (op < 0x72 && handler(v, op) != 0)
                break;
        }
        pp_st_u32(v + 0xA4, pp_ld_u32(v + 0xA4) + pp_ld_u32(TICKS));
        return;
    }

    /* .L80024880: waiting */
    t = pp_ld_u32(v + 0xA4);
    f = pp_ld_u32(v + 0x24);
    pp_st_u32(v + 0xA4, t + pp_ld_u32(TICKS));
    if ((f & 4) && !(f & 0x40000000u) && (f & 8)) {
        u32 now = pp_ld_u32(v + 0xA4);
        pp_st_u32(v + 0x24, f & ~4u);
        f = pp_ld_u32(v + 0x24);
        pp_st_u32(v + 0x9C, 0);
        pp_st_u32(v + 0xA0, now);
    }
    if (f & 0x100000u) {
        if (pp_call_i(0x8001467Cu, "i", "hwIsActive", 1, pp_ai(pp_ld_u32(v + 0x60) & 0xFF)) == 0) {
            u32 fl = pp_ld_u32(v + 0x24), now = pp_ld_u32(v + 0xA4);
            pp_st_u32(v + 0x24, fl & 0xFFEFFFFFu);
            pp_st_u32(v + 0x9C, 0);
            pp_st_u32(v + 0xA0, now);
        }
    }
    t = pp_ld_u32(v + 0x9C);
    if (t == 0xFFFFFFFFu)
        return;
    if (pp_ld_u32(v + 0xA4) < t)
        return;
    pp_st_u32(v + 0xA0, t);
    pp_st_u32(v + 0x9C, 0);
}

PPRet pp_thunk_macHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_macHandle(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_macHandle = { "macHandle", 0x80023E9Cu, "i", 'v', 32, pp_thunk_macHandle, 'o' };
