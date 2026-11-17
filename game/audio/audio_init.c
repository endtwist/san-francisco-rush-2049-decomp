/*
 * audio_init — starts the audio system or re-initialises MusyX.
 *
 * Takes three arguments; their low bytes go to sndInit / snd_reinit as (a0, a2,
 * a1) after the rate 0x5622. u8 0x80151960 is set to (a2 < 1), and the flags
 * word passed on is 0x80000 in that case, else 0x10000.
 *
 * First call (s8 0x8011EAA4 == 0): creates the message queue 0x80152750, the
 * DMA-list thread (0x80035260, id 3, priority 10) and the audio thread
 * (0x800350B0, id 9, priority 9), calls race_load_slots_reset, requests,
 * activates and hooks resources 6, 7 and 8 (their data pointers go to
 * 0x80152464, 0x801526D8 and 0x80152690), sets 0x801525FC to 0x39B40 (the ROM
 * offset of the sample bank) and calls snd_set_hooks(0x8011EAAC). Engine start:
 * if already initialised it calls sndSilence, waits until sndIsIdle, pops four
 * groups, calls sndQuit and then snd_reinit; otherwise it calls sndInit and
 * sets 0x8011EAA4 to 1.
 *
 * Either way it then pushes the sample groups for the four u16 ids at
 * 0x8011F0A2 + 4 * k with sndPushGroup, sets sndVolume(0x7F, 0, 0xFF) and
 * sndMasterVolume(0x7F, 0, 1, 1), calls voices_init(a1) and sets s32 0x8011EAA0
 * to -1. The ROM keeps its arguments in the caller's argument home slots and
 * reads the bytes back from there; the port keeps that (PP_FRAME_ROM).
 *
 * ROM: 0x800A5D34 (836 bytes)
 */
#include "pp_rt.h"

void pp_audio_init(u32 a0, u32 a1, u32 a2)
{
    PP_FRAME_ROM(fp, 0x30);
    u32 t7 = (s32)a2 < 1 ? 1u : 0u, v, s0;
    pp_st_u32(fp + 0x30, a0);
    pp_st_u32(fp + 0x34, a1);
    pp_st_u32(fp + 0x38, a2);
    pp_st_u8(0x80151960u, (u8)t7);
    pp_st_u32(fp + 0x2C, (t7 & 0xFF) ? 0x80000u : 0x10000u);
    v = (u32)(s32)pp_ld_s8(0x8011EAA4u);
    if (v == 0) {
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x80152750u), pp_ai(0x8015276Cu), pp_ai(1));
        pp_call_v(0x80006F30u, "iiiiii", "osCreateThread", 6, pp_ai(0x80035260u), pp_ai(3), pp_ai(0x8008AC74u),
                  pp_ai(0), pp_ai(0x80033EA0u), pp_ai(10));
        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x80035260u));
        pp_call_v(0x80006F30u, "iiiiii", "osCreateThread", 6, pp_ai(0x800350B0u), pp_ai(9), pp_ai(0x8008AA40u),
                  pp_ai(0), pp_ai(0x8002F660u), pp_ai(9));
        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x800350B0u));
        pp_call_v(0x800A5BB8u, "", "race_load_slots_reset", 0);
        {
            static const u32 dst[3] = {0x80152464u, 0x801526D8u, 0x80152690u};
            for (u32 k = 0; k < 3; k++) {
                s0 = pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai(6 + k), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0));
                pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai(s0));
                pp_call_v(0x80096288u, "iii", "res_debug_hook", 3, pp_ai(s0), pp_ai(0), pp_ai(0));
                pp_st_u32(dst[k], pp_ld_u32(0x80156D44u + s0 * 20u));
            }
        }
        pp_st_u32(0x801525FCu, 0x39B40u);
        pp_call_v(0x80020598u, "i", "snd_set_hooks", 1, pp_ai(0x8011EAACu));
        v = (u32)(s32)pp_ld_s8(0x8011EAA4u);
    }
    if (v != 0) {
        pp_call_v(0x80020274u, "", "sndSilence", 0);
        while (pp_call_i(0x800202C4u, "", "sndIsIdle", 0) == 0)
            pp_spin();   /* ROM 0x800A5F5C..64: polls until the audio thread has idled every voice */
        for (s0 = 0; s0 != 4; s0++)
            pp_call_v(0x800154A4u, "", "sndPopGroup", 0);
        pp_call_v(0x800109C0u, "", "sndQuit", 0);
        pp_call_i(0x800108E0u, "iiiiii", "snd_reinit", 6, pp_ai(0x5622), pp_ai(pp_ld_u8(fp + 0x33)),
                  pp_ai(pp_ld_u8(fp + 0x3B)), pp_ai(pp_ld_u8(fp + 0x37)), pp_ai(0), pp_ai(pp_ld_u32(fp + 0x2C)));
    } else {
        pp_call_i(0x80010840u, "iiiiii", "sndInit", 6, pp_ai(0x5622), pp_ai(pp_ld_u8(fp + 0x33)),
                  pp_ai(pp_ld_u8(fp + 0x3B)), pp_ai(pp_ld_u8(fp + 0x37)), pp_ai(0), pp_ai(pp_ld_u32(fp + 0x2C)));
        pp_st_u8(0x8011EAA4u, 1);
    }
    for (s0 = 0x8011F0A0u; s0 != 0x8011F0B0u; s0 += 4)
        pp_call_v(0x8001536Cu, "iiiii", "sndPushGroup", 5, pp_ai(pp_ld_u32(0x80152464u)), pp_ai(pp_ld_u16(s0 + 2)),
                  pp_ai(pp_ld_u32(0x801525FCu)), pp_ai(pp_ld_u32(0x80152690u)), pp_ai(pp_ld_u32(0x801526D8u)));
    pp_call_v(0x8002043Cu, "iii", "sndVolume", 3, pp_ai(0x7F), pp_ai(0), pp_ai(0xFF));
    pp_call_v(0x80020494u, "iiii", "sndMasterVolume", 4, pp_ai(0x7F), pp_ai(0), pp_ai(1), pp_ai(1));
    pp_call_v(0x800A4CB8u, "i", "voices_init", 1, pp_ai(pp_ld_u32(fp + 0x34)));
    pp_st_u32(0x8011EAA0u, 0xFFFFFFFFu);
}

PPRet pp_thunk_audio_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_audio_init(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_audio_init = { "audio_init", 0x800A5D34u, "iii", 'v', 32, pp_thunk_audio_init, 'o' };
