/*
 * audio_dsp_process — copies the checkpoint header, resets section state.
 *
 * Copies 812 bytes from *0x80153F20 to cp_hdr (0x80151CE8). The three selected
 * section fields (+2, +4, +6) start at -1 and the limit (+0) is set to 90. Over
 * the sections (80-byte records from +12, count at +8) the first one with flag
 * bit 4 becomes selected_a (+2), bit 1 selected_b (+4) and bit 2 selected_c
 * (+6). Every section's 20 s16 cells (+34) are cleared and both of its timers
 * (+30, +32) are set to 45. A selection still negative afterwards becomes 0.
 *
 * ROM: 0x800BADE0 (388 bytes)
 */
#include "pp_rt.h"

void pp_audio_dsp_process(void);

void pp_audio_dsp_process(void)
{
    {
        s16 i;
        s16 j;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80151CE8u), pp_ai(pp_ld_u32(0x80153F20u)), pp_ai(812));
        pp_st_s16(0x80151CE8u + 6 /*Track812.selected_c*/, -1);
        pp_st_s16(0x80151CE8u + 2 /*Track812.selected_a*/, pp_ld_s16(0x80151CE8u + 6 /*Track812.selected_c*/));
        pp_st_s16(0x80151CE8u + 4 /*Track812.selected_b*/, pp_ld_s16(0x80151CE8u + 2 /*Track812.selected_a*/));
        pp_st_s16(0x80151CE8u + 0 /*Track812.limit*/, 90);
        for (i = 0; i < pp_ld_s16(0x80151CE8u + 8 /*Track812.count*/); i++)
            {
                for (j = 0; j < 3; j++)
                    {
                    }
                if (pp_ld_s16(0x80151CE8u + 4 /*Track812.selected_b*/) < 0 && (pp_ld_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 28 /*Track80.flags*/) & 1))
                    pp_st_s16(0x80151CE8u + 4 /*Track812.selected_b*/, i);
                if (pp_ld_s16(0x80151CE8u + 2 /*Track812.selected_a*/) < 0 && (pp_ld_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 28 /*Track80.flags*/) & 4))
                    pp_st_s16(0x80151CE8u + 2 /*Track812.selected_a*/, i);
                if (pp_ld_s16(0x80151CE8u + 6 /*Track812.selected_c*/) < 0 && (pp_ld_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 28 /*Track80.flags*/) & 2))
                    pp_st_s16(0x80151CE8u + 6 /*Track812.selected_c*/, i);
                for (j = 0; j < 20; j++)
                    pp_st_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 34 /*Track80.cells*/ + (u32)j * 2u, 0);
                pp_st_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 32 /*Track80.timer_b*/, 45);
                pp_st_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 30 /*Track80.timer_a*/, pp_ld_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 32 /*Track80.timer_b*/));
            }
        if (pp_ld_s16(0x80151CE8u + 4 /*Track812.selected_b*/) < 0)
            pp_st_s16(0x80151CE8u + 4 /*Track812.selected_b*/, 0);
        if (pp_ld_s16(0x80151CE8u + 2 /*Track812.selected_a*/) < 0)
            pp_st_s16(0x80151CE8u + 2 /*Track812.selected_a*/, 0);
        if (pp_ld_s16(0x80151CE8u + 6 /*Track812.selected_c*/) < 0)
            pp_st_s16(0x80151CE8u + 6 /*Track812.selected_c*/, 0);
    }
}

PPRet pp_thunk_audio_dsp_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_dsp_process();
    return r;
}
const PPPortInfo pp_info_audio_dsp_process = { "audio_dsp_process", 0x800BADE0u, "", 'v', 32, pp_thunk_audio_dsp_process, 'g' };
