/*
 * race_hud_release — releases the records screen's blits and scene nodes.
 *
 * Takes no arguments. If the blit handle at 0x80154198 is set, it calls
 * ui_boxes_release_all(1), removes that blit (RemoveBlit) and clears the handle.
 * For each player (count at 0x80151AD0) it clears the next entry of the table at
 * 0x80154350 and frees the scene node whose id is stored at 0x801541A8, and the
 * node at 0x801541DC, marking each id -1; then it clears 0x80154360. The blit at
 * 0x801541A0 is removed the same way. When the game mode (0x8014A110) is 4 or 6
 * it finally calls the overlay routine at 0x8039244C.
 *
 * ROM: 0x800D58CC (312 bytes)
 */
#include "pp_rt.h"

void pp_race_hud_release(void);

void pp_race_hud_release(void)
{
    {
        u32 var_s0;
        s16 temp_v0;
        u32 var_s3;
        s32 var_s2;
        if (pp_ld_s32(0x80154198u) != 0)
            {
                pp_call_v(0x800B45BCu, "i", "ui_boxes_release_all", 1, pp_ai(1));
                pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x80154198u)));
                pp_st_s32(0x80154198u, 0);
                var_s2 = 0;
                if ((s16)pp_ld_u16(0x80151AD0u) > 0)
                    {
                        var_s0 = 0x801541A8u;
                        var_s3 = 0x80154350u;
                        do
                            {
                                temp_v0 = pp_ld_s16(var_s0);
                                pp_st_s32(var_s3, 0);
                                if (temp_v0 != -1)
                                    {
                                        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)temp_v0), pp_ai(0), pp_ai(0));
                                        pp_st_s16(var_s0, -1);
                                    }
                                if (pp_ld_s16(0x801541DCu) != -1)
                                    {
                                        temp_v0 = pp_ld_s16(0x801541DCu);
                                        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)temp_v0), pp_ai(0), pp_ai(0));
                                        pp_st_s16(0x801541DCu, -1);
                                    }
                                var_s2 = var_s2 + 1;
                                var_s3 = var_s3 + 1 * 4u;
                            }
                        while (var_s2 < (s16)pp_ld_u16(0x80151AD0u));
                    }
                pp_st_s32(0x80154360u, 0);
            }
        var_s0 = 0x801541DCu + 52 * 2u;
        if (pp_ld_s32(0x801541A0u) != 0)
            {
                pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x801541A0u)));
                pp_st_s32(0x801541A0u, 0);
            }
        if (pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4)
            {
                (s32)pp_call_i(0x8039244Cu, "", "func_8039244c", 0);
            }
    }
}

PPRet pp_thunk_race_hud_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_hud_release();
    return r;
}
const PPPortInfo pp_info_race_hud_release = { "race_hud_release", 0x800D58CCu, "", 'v', 32, pp_thunk_race_hud_release, 'g' };
