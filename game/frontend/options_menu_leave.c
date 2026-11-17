/*
 * options_menu_leave — tears down the options screen.
 *
 * Outside the attract states it stops the screen's sounds (ui_boxes_release_all) and clears 0x80116DA4; then removes the screen's blits and releases its models.
 *
 * ROM: 0x800DA0BC (184 bytes)
 */
#include "pp_rt.h"

void pp_options_menu_leave(void);

void pp_options_menu_leave(void)
{
    {
        u32 new_var;
        u8 new_var2;
        u32 var_s0;
        s32 temp_v0;
        if (!(pp_ld_s32(0x801174B4u) & 2080636926))
            {
                pp_call_v(0x800B45BCu, "i", "ui_boxes_release_all", 1, pp_ai(0));
                pp_st_s32(0x80116DA4u, 0);
            }
        do
            {
                if (pp_ld_s32(0x80116D98u) != 0)
                    {
                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(0x80116D98u)));
                        pp_st_s32(0x80116D98u, 0);
                    }
                new_var2 = 0;
                pp_call_v(0x800B557Cu, "", "view_frame_quads_free", 0);
                var_s0 = 0x8011650Cu;
                do
                    {
                        temp_v0 = pp_ld_s32(var_s0 + 4 * 1u);
                        new_var = var_s0 + 4 * 1u;
                        if (temp_v0 != -1)
                            {
                                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s16)temp_v0), pp_ai((u32)(s32)new_var2), pp_ai((u32)(s32)new_var2));
                                pp_st_s32(new_var, -1);
                            }
                        var_s0 = var_s0 + 16 * 4u;
                    }
                while (var_s0 != 0x80116D0Cu);
            }
        while (0 != 0);
        pp_st_s32(0x80116D0Cu, new_var2);
        pp_st_s8(0x80116D94u, (s8)new_var2);
    }
}

PPRet pp_thunk_options_menu_leave(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_leave();
    return r;
}
const PPPortInfo pp_info_options_menu_leave = { "options_menu_leave", 0x800DA0BCu, "", 'v', 32, pp_thunk_options_menu_leave, 'g' };
