/*
 * pause_panel_clear — removes the pause panel's blits.
 *
 * Switches on the panel kind (0x801170FC). Kind 0 removes the panel blit (0x80117338) and runs profile_options_sync for each player with a profile; other kinds remove their blits (0x8011733C..0x80117348) and clear sounds
 * (ui_boxes_release_all).
 *
 * ROM: 0x800B4E68 (328 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_pause_panel_clear(void);

void pp_pause_panel_clear(void)
{
    {
        s32 i;
        u32 player;
        switch (pp_ld_u32(0x801170FCu))
            {
                case ((u32)0):
                    if (LD(pause_panel.blit_kind_1))
                        {
                            RemoveBlit(LD(pause_panel.blit_kind_1));
                            ST(pause_panel.blit_kind_1, 0);
                        }
                player = 0x8014A118u;
                for (i = 0; i < LD(g_num_humans); i++, ({ u32 _o = player; player += 76u; _o; }))
                    {
                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/))
                            profile_options_sync(pp_ld_u32(player + 72 /*Player.handle*/));
                    }
                case ((u32)1):
                    case ((u32)2):
                        case ((u32)3):
                            case ((u32)4):
                                case ((u32)5):
                                    case ((u32)6):
                                        case ((u32)7):
                                            case ((u32)8):
                                                if (LD(pause_panel.blit_shared))
                                                    {
                                                        RemoveBlit(LD(pause_panel.blit_shared));
                                                        ST(pause_panel.blit_shared, 0);
                                                    }
                if (LD(pause_panel.blit_kind_6))
                    {
                        RemoveBlit(LD(pause_panel.blit_kind_6));
                        ST(pause_panel.blit_kind_6, 0);
                    }
                if (LD(pause_panel.blit_kind_8))
                    {
                        RemoveBlit(LD(pause_panel.blit_kind_8));
                        ST(pause_panel.blit_kind_8, 0);
                    }
                if (LD(pause_panel.blit_kind_7))
                    {
                        RemoveBlit(LD(pause_panel.blit_kind_7));
                        ST(pause_panel.blit_kind_7, 0);
                    }
                break;
            }
        ui_boxes_release_all(0);
        ST(pause_panel.box, 0);
    }
}

PPRet pp_thunk_pause_panel_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pause_panel_clear();
    return r;
}
const PPPortInfo pp_info_pause_panel_clear = { "pause_panel_clear", 0x800B4E68u, "", 'v', 32, pp_thunk_pause_panel_clear, 'g' };
