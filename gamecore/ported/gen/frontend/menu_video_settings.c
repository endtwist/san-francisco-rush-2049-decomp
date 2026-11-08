/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_video_settings
 *   ROM addr : 0x800CF290   size: 228 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_video_settings.c (byte-matched; lock src/blob/menu_video_settings.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_video_settings.c (see docs/058). */
#include "pp_rt.h"

void pp_menu_video_settings(u32 arg0);

/* menu_video_settings @ 0x800CF290: mechanically ported by port.py */
void pp_menu_video_settings(u32 arg0)
{
    {
        f32 temp_f2;
        f32 temp_f2_2;
        f32 temp_f2_3;
        (temp_f2 = (f32)((pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai((u32)(((u32)((((u32)(((u32)(arg0))) + (u32)(748) * 1u))))))) * pp_ld_f32(0x80124118u))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((748)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((748)) * 1u))))) * temp_f2)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((752)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((752)) * 1u))))) * temp_f2)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((756)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((756)) * 1u))))) * temp_f2)))));
        (temp_f2_2 = (f32)((pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai((u32)(((u32)((((u32)(((u32)(arg0))) + (u32)(760) * 1u))))))) * pp_ld_f32(0x8012411Cu))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((760)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((760)) * 1u))))) * temp_f2_2)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((764)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((764)) * 1u))))) * temp_f2_2)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((768)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((768)) * 1u))))) * temp_f2_2)))));
        (temp_f2_3 = (f32)((pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai((u32)(((u32)((((u32)(((u32)(arg0))) + (u32)(772) * 1u))))))) * pp_ld_f32(0x80124120u))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((772)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((772)) * 1u))))) * temp_f2_3)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((776)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((776)) * 1u))))) * temp_f2_3)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((780)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((780)) * 1u))))) * temp_f2_3)))));
    }
}

PPRet pp_thunk_menu_video_settings(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_video_settings((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_video_settings = { "menu_video_settings", 0x800CF290u, "i", 'v', 32, pp_thunk_menu_video_settings, 'g' };
