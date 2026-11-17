/*
 * view_frame_quads_free — releases one blit handle and four polygon records.
 *
 * If the s32 at 0x80114624 is non-zero it is passed to RemoveBlit and cleared.
 * Then each non-zero s32 in the four slots at 0x80114628..0x80114637 is freed
 * with poly_record_free and set to 0. Despite the name nothing here touches
 * sound.
 *
 * ROM: 0x800B557C (120 bytes)
 */
#include "pp_rt.h"

void pp_view_frame_quads_free(void);

void pp_view_frame_quads_free(void)
{
    {
        u32 var_s0;
        s32 temp_a0;
        if (pp_ld_s32(0x80114624u) != 0)
            {
                pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x80114624u)));
                pp_st_s32(0x80114624u, 0);
            }
        do
            {
                var_s0 = 0x80114628u;
                do
                    {
                        temp_a0 = pp_ld_s32(var_s0);
                        if (temp_a0 != 0)
                            {
                                pp_call_v(0x8008D0C0u, "i", "poly_record_free", 1, pp_ai((u32)temp_a0));
                                pp_st_s32(var_s0, 0);
                            }
                        var_s0 += 1 * 4u;
                    }
                while (var_s0 != 0x80114638u);
            }
        while (0);
    }
}

PPRet pp_thunk_view_frame_quads_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_frame_quads_free();
    return r;
}
const PPPortInfo pp_info_view_frame_quads_free = { "view_frame_quads_free", 0x800B557Cu, "", 'v', 32, pp_thunk_view_frame_quads_free, 'g' };
