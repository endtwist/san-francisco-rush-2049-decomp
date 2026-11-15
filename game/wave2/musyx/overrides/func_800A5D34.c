/* gamecore/wave2/musyx/overrides/func_800A5D34.c — HAND decompilation (game-side audio start-up).
 *   function : func_800A5D34   ROM addr 0x800A5D34   size 836
 *   why      : the first audio stub the decompiled boot reaches (docs/072 sec. 6: called from the
 *              graphics start-up 0x800C8B8C with (a0 & 0xFF, a1, a2)); the vehicle batch lists the
 *              address as "car_shadow_render" with no usable candidate (the game.c draft is a
 *              different function). Written from the disassembly (mdisasm.py 0x800A5D34 0x344).
 *   what     : u8 0x80151960 = (a2 < 1); stack word +0x2C = 0x80000 if so, else 0x10000.
 *              First call (s8 0x8011EAA4 == 0):
 *                - osCreateMesgQueue(0x80152750 audio-task done queue, 0x8015276C, 1);
 *                - osCreateThread/osStartThread: thread 0x80035260 (id 3, the DMA-list thread
 *                  task_complete_signal 0x8008AC74, sp 0x80033EA0, pri 10) and thread
 *                  0x800350B0 (id 9, the audio thread 0x8008AA40, sp 0x8002F660, pri 9);
 *                - func_800A5BB8(); three resources 6 / 7 / 8 through the resource request
 *                  0x80097798(k, 0, 0, 0, 0) + 0x8009638C(slot) + 0x80096288(slot, 0, 0), their
 *                  data pointers (slot table 0x80156D44 + 20 slot) -> 0x80152464 / 0x801526D8 /
 *                  0x80152690 (each stored just before the next request, as the ROM's delay slots
 *                  do); 0x801525FC = 0x39B40 (the ROM offset of the sample bank, an immediate);
 *                  func_80020598(0x8011EAAC).
 *              Engine start: if 0x8011EAA4 was set (re-init): func_80020274, poll func_800202C4
 *              until nonzero, func_800154A4 x 4, func_800109C0, func_800108E0(0x5622, a0 & 0xFF,
 *              a2 & 0xFF, a1 & 0xFF, 0, word +0x2C); else func_80010840(same arguments) and
 *              0x8011EAA4 = 1.
 *              Then for the 4 u16 ids at 0x8011F0A2 + 4 k: func_8001536C(*0x80152464, id,
 *              *0x801525FC, *0x80152690, *0x801526D8); func_8002043C(0x7F, 0, 0xFF);
 *              func_80020494(0x7F, 0, 1, 1); func_800A4CB8(a1); s32 0x8011EAA0 = -1.
 *              The ROM spills a0..a2 into its caller's o32 home slots (sp+0x30..0x38) and reads
 *              the bytes back from there: kept (PP_FRAME_ROM).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_800A5D34(u32 a0, u32 a1, u32 a2)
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
        pp_call_v(0x800A5BB8u, "", "func_800A5BB8", 0);
        {
            static const u32 dst[3] = {0x80152464u, 0x801526D8u, 0x80152690u};
            for (u32 k = 0; k < 3; k++) {
                s0 = pp_call_i(0x80097798u, "iiiii", "audio_frame_sync", 5, pp_ai(6 + k), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0));
                pp_call_v(0x8009638Cu, "i", "func_8009638C", 1, pp_ai(s0));
                pp_call_v(0x80096288u, "iii", "func_80096288", 3, pp_ai(s0), pp_ai(0), pp_ai(0));
                pp_st_u32(dst[k], pp_ld_u32(0x80156D44u + s0 * 20u));
            }
        }
        pp_st_u32(0x801525FCu, 0x39B40u);
        pp_call_v(0x80020598u, "i", "func_80020598", 1, pp_ai(0x8011EAACu));
        v = (u32)(s32)pp_ld_s8(0x8011EAA4u);
    }
    if (v != 0) {
        pp_call_v(0x80020274u, "", "func_80020274", 0);
        while (pp_call_i(0x800202C4u, "", "func_800202C4", 0) == 0)
            pp_spin();   /* ROM 0x800A5F5C..64: polls until the audio thread has idled every voice (cleanup C1, docs/122) */
        for (s0 = 0; s0 != 4; s0++)
            pp_call_v(0x800154A4u, "", "func_800154A4", 0);
        pp_call_v(0x800109C0u, "", "func_800109C0", 0);
        pp_call_i(0x800108E0u, "iiiiii", "func_800108E0", 6, pp_ai(0x5622), pp_ai(pp_ld_u8(fp + 0x33)),
                  pp_ai(pp_ld_u8(fp + 0x3B)), pp_ai(pp_ld_u8(fp + 0x37)), pp_ai(0), pp_ai(pp_ld_u32(fp + 0x2C)));
    } else {
        pp_call_i(0x80010840u, "iiiiii", "func_80010840", 6, pp_ai(0x5622), pp_ai(pp_ld_u8(fp + 0x33)),
                  pp_ai(pp_ld_u8(fp + 0x3B)), pp_ai(pp_ld_u8(fp + 0x37)), pp_ai(0), pp_ai(pp_ld_u32(fp + 0x2C)));
        pp_st_u8(0x8011EAA4u, 1);
    }
    for (s0 = 0x8011F0A0u; s0 != 0x8011F0B0u; s0 += 4)
        pp_call_v(0x8001536Cu, "iiiii", "func_8001536C", 5, pp_ai(pp_ld_u32(0x80152464u)), pp_ai(pp_ld_u16(s0 + 2)),
                  pp_ai(pp_ld_u32(0x801525FCu)), pp_ai(pp_ld_u32(0x80152690u)), pp_ai(pp_ld_u32(0x801526D8u)));
    pp_call_v(0x8002043Cu, "iii", "func_8002043C", 3, pp_ai(0x7F), pp_ai(0), pp_ai(0xFF));
    pp_call_v(0x80020494u, "iiii", "func_80020494", 4, pp_ai(0x7F), pp_ai(0), pp_ai(1), pp_ai(1));
    pp_call_v(0x800A4CB8u, "i", "func_800A4CB8", 1, pp_ai(pp_ld_u32(fp + 0x34)));
    pp_st_u32(0x8011EAA0u, 0xFFFFFFFFu);
}

PPRet pp_thunk_func_800A5D34(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_800A5D34(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A5D34 = { "func_800A5D34", 0x800A5D34u, "iii", 'v', 32, pp_thunk_func_800A5D34, 'o' };
