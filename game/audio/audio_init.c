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
#include "rom_calls.h"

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
        rom_osCreateMesgQueue(0x80152750u, 0x8015276Cu, 1);
        osCreateThread(0x80035260u, 3, 0x8008AC74u, 0, 0x80033EA0u, 10);
        osStartThread(0x80035260u);
        osCreateThread(0x800350B0u, 9, 0x8008AA40u, 0, 0x8002F660u, 9);
        osStartThread(0x800350B0u);
        rom_race_load_slots_reset();
        {
            static const u32 dst[3] = {0x80152464u, 0x801526D8u, 0x80152690u};
            for (u32 k = 0; k < 3; k++) {
                s0 = res_request(6 + k, 0, 0, 0, 0);
                res_slot_activate(s0);
                res_debug_hook(s0, 0, 0);
                pp_st_u32(dst[k], pp_ld_u32(0x80156D44u + s0 * 20u));
            }
        }
        pp_st_u32(0x801525FCu, 0x39B40u);
        snd_set_hooks(0x8011EAACu);
        v = (u32)(s32)pp_ld_s8(0x8011EAA4u);
    }
    if (v != 0) {
        pp_call_v(0x80020274u, "", "sndSilence", 0);
        while (sndIsIdle() == 0)
            pp_spin();   /* ROM 0x800A5F5C..64: polls until the audio thread has idled every voice */
        for (s0 = 0; s0 != 4; s0++)
            pp_call_v(0x800154A4u, "", "sndPopGroup", 0);
        sndQuit();
        snd_reinit(0x5622, pp_ld_u8(fp + 0x33), pp_ld_u8(fp + 0x3B), pp_ld_u8(fp + 0x37), 0, pp_ld_u32(fp + 0x2C));
    } else {
        sndInit(0x5622, pp_ld_u8(fp + 0x33), pp_ld_u8(fp + 0x3B), pp_ld_u8(fp + 0x37), 0, pp_ld_u32(fp + 0x2C));
        pp_st_u8(0x8011EAA4u, 1);
    }
    for (s0 = 0x8011F0A0u; s0 != 0x8011F0B0u; s0 += 4)
        pp_call_v(0x8001536Cu, "iiiii", "sndPushGroup", 5, pp_ai(pp_ld_u32(0x80152464u)), pp_ai(pp_ld_u16(s0 + 2)),
                  pp_ai(pp_ld_u32(0x801525FCu)), pp_ai(pp_ld_u32(0x80152690u)), pp_ai(pp_ld_u32(0x801526D8u)));
    sndVolume(0x7F, 0, 0xFF);
    sndMasterVolume(0x7F, 0, 1, 1);
    voices_init(pp_ld_u32(fp + 0x34));
    pp_st_u32(0x8011EAA0u, 0xFFFFFFFFu);
}

PPRet pp_thunk_audio_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_audio_init(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_audio_init = { "audio_init", 0x800A5D34u, "iii", 'v', 32, pp_thunk_audio_init, 'o' };
