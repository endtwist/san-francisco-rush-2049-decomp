/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pause_panel_clear
 *   ROM addr : 0x800B4E68   size: 328 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_cleanup_a101/group.c (byte-matched; lock src/blob/groups/codex_cleanup_a101/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/pause_panel_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_pause_panel_clear(void);

/* pause_panel_clear @ 0x800B4E68: mechanically ported by port.py */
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
        pp_call_v(0x800B45BCu, "i", "sound_handles_clear", 1, pp_ai(0));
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
