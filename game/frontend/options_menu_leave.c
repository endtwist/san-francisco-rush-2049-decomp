/*
 * options_menu_leave — tears down the options screen.
 *
 * Outside the attract states it stops the screen's sounds (ui_boxes_release_all) and clears 0x80116DA4; then removes the screen's blits and releases its models.
 *
 * ROM: 0x800DA0BC (184 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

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
                ui_boxes_release_all(0);
                pp_st_s32(0x80116DA4u, 0);
            }
        do
            {
                if (LD(options_menu.blit) != 0)
                    {
                        RemoveBlit(pp_ld_s32(0x80116D98u));
                        ST(options_menu.blit, 0);
                    }
                new_var2 = 0;
                view_frame_quads_free();
                var_s0 = 0x8011650Cu;
                do
                    {
                        temp_v0 = pp_ld_s32(var_s0 + 4 * 1u);
                        new_var = var_s0 + 4 * 1u;
                        if (temp_v0 != -1)
                            {
                                scene_node_free((s16)temp_v0, (s32)new_var2, (s32)new_var2);
                                pp_st_s32(new_var, -1);
                            }
                        var_s0 = var_s0 + 16 * 4u;
                    }
                while (var_s0 != 0x80116D0Cu);
            }
        while (0 != 0);
        ST(options_menu.list_mode, new_var2);
        ST(options_menu.built, (s8)new_var2);
    }
}

PPRet pp_thunk_options_menu_leave(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_leave();
    return r;
}
const PPPortInfo pp_info_options_menu_leave = { "options_menu_leave", 0x800DA0BCu, "", 'v', 32, pp_thunk_options_menu_leave, 'g' };
