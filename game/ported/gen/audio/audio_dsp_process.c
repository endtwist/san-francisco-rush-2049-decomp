/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_dsp_process
 *   ROM addr : 0x800BADE0   size: 388 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_dsp_process.c (byte-matched; lock src/blob/audio_dsp_process.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_dsp_process.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_dsp_process(void);

/* audio_dsp_process @ 0x800BADE0: mechanically ported by port.py */
void pp_audio_dsp_process(void)
{
    {
        s16 i;
        s16 j;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(0x80151CE8u)))), pp_ai((u32)(((u32)(pp_ld_u32(0x80153F20u))))), pp_ai((u32)(((u32)(812)))));
        pp_st_s16((0x80151CE8u + 6 /*Track812.selected_c*/), ((s16)((-1))));
        pp_st_s16((0x80151CE8u + 2 /*Track812.selected_a*/), pp_ld_s16((0x80151CE8u + 6 /*Track812.selected_c*/)));
        pp_st_s16((0x80151CE8u + 4 /*Track812.selected_b*/), pp_ld_s16((0x80151CE8u + 2 /*Track812.selected_a*/)));
        pp_st_s16((0x80151CE8u + 0 /*Track812.limit*/), ((s16)(90)));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(pp_ld_s16((0x80151CE8u + 8 /*Track812.count*/))))); (i++))
            {
                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 3); (j++))
                    {
                    }
                if (((((s32)(pp_ld_s16((0x80151CE8u + 4 /*Track812.selected_b*/)))) < 0) && ((((s32)(pp_ld_s16((((0x80151CE8u + 12 /*Track812.tracks*/) + (u32)(i) * 80u) + 28 /*Track80.flags*/)))) & 1))))
                    pp_st_s16((0x80151CE8u + 4 /*Track812.selected_b*/), i);
                if (((((s32)(pp_ld_s16((0x80151CE8u + 2 /*Track812.selected_a*/)))) < 0) && ((((s32)(pp_ld_s16((((0x80151CE8u + 12 /*Track812.tracks*/) + (u32)(i) * 80u) + 28 /*Track80.flags*/)))) & 4))))
                    pp_st_s16((0x80151CE8u + 2 /*Track812.selected_a*/), i);
                if (((((s32)(pp_ld_s16((0x80151CE8u + 6 /*Track812.selected_c*/)))) < 0) && ((((s32)(pp_ld_s16((((0x80151CE8u + 12 /*Track812.tracks*/) + (u32)(i) * 80u) + 28 /*Track80.flags*/)))) & 2))))
                    pp_st_s16((0x80151CE8u + 6 /*Track812.selected_c*/), i);
                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 20); (j++))
                    pp_st_s16(((((0x80151CE8u + 12 /*Track812.tracks*/) + (u32)(i) * 80u) + 34 /*Track80.cells*/) + (u32)(j) * 2u), ((s16)(0)));
                pp_st_s16((((0x80151CE8u + 12 /*Track812.tracks*/) + (u32)(i) * 80u) + 32 /*Track80.timer_b*/), ((s16)(45)));
                pp_st_s16((((0x80151CE8u + 12 /*Track812.tracks*/) + (u32)(i) * 80u) + 30 /*Track80.timer_a*/), pp_ld_s16((((0x80151CE8u + 12 /*Track812.tracks*/) + (u32)(i) * 80u) + 32 /*Track80.timer_b*/)));
            }
        if ((((s32)(pp_ld_s16((0x80151CE8u + 4 /*Track812.selected_b*/)))) < 0))
            pp_st_s16((0x80151CE8u + 4 /*Track812.selected_b*/), ((s16)(0)));
        if ((((s32)(pp_ld_s16((0x80151CE8u + 2 /*Track812.selected_a*/)))) < 0))
            pp_st_s16((0x80151CE8u + 2 /*Track812.selected_a*/), ((s16)(0)));
        if ((((s32)(pp_ld_s16((0x80151CE8u + 6 /*Track812.selected_c*/)))) < 0))
            pp_st_s16((0x80151CE8u + 6 /*Track812.selected_c*/), ((s16)(0)));
    }
}

PPRet pp_thunk_audio_dsp_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_dsp_process();
    return r;
}
const PPPortInfo pp_info_audio_dsp_process = { "audio_dsp_process", 0x800BADE0u, "", 'v', 32, pp_thunk_audio_dsp_process, 'g' };
