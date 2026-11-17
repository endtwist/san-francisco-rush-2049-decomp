/*
 * pause_panel_clear — removes the pause panel's blits.
 *
 * Switches on the panel kind (0x801170FC). Kind 0 removes the panel blit (0x80117338) and runs profile_options_sync for each player with a profile; other kinds remove their blits (0x8011733C..0x80117348) and clear sounds
 * (ui_boxes_release_all).
 *
 * ROM: 0x800B4E68 (328 bytes)
 */
#include "pp_rt.h"

void pp_pause_panel_clear(void);

void pp_pause_panel_clear(void)
{
    {
        s32 i;
        u32 player;
        switch (pp_ld_u32(0x801170FCu))
            {
                case ((u32)0):
                    if (pp_ld_u32(0x80117338u))
                        {
                            pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x80117338u)));
                            pp_st_u32(0x80117338u, 0);
                        }
                player = 0x8014A118u;
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++, ({ u32 _o = player; player += 76u; _o; }))
                    {
                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/))
                            pp_call_v(0x800B4DA4u, "i", "profile_options_sync", 1, pp_ai(pp_ld_u32(player + 72 /*Player.handle*/)));
                    }
                case ((u32)1):
                    case ((u32)2):
                        case ((u32)3):
                            case ((u32)4):
                                case ((u32)5):
                                    case ((u32)6):
                                        case ((u32)7):
                                            case ((u32)8):
                                                if (pp_ld_u32(0x8011733Cu))
                                                    {
                                                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x8011733Cu)));
                                                        pp_st_u32(0x8011733Cu, 0);
                                                    }
                if (pp_ld_u32(0x80117340u))
                    {
                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x80117340u)));
                        pp_st_u32(0x80117340u, 0);
                    }
                if (pp_ld_u32(0x80117344u))
                    {
                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x80117344u)));
                        pp_st_u32(0x80117344u, 0);
                    }
                if (pp_ld_u32(0x80117348u))
                    {
                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x80117348u)));
                        pp_st_u32(0x80117348u, 0);
                    }
                break;
            }
        pp_call_v(0x800B45BCu, "i", "ui_boxes_release_all", 1, pp_ai(0));
        pp_st_u32(0x8011734Cu, 0);
    }
}

PPRet pp_thunk_pause_panel_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pause_panel_clear();
    return r;
}
const PPPortInfo pp_info_pause_panel_clear = { "pause_panel_clear", 0x800B4E68u, "", 'v', 32, pp_thunk_pause_panel_clear, 'g' };
