/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : pause_menu_draw   ROM addr : 0x8010B7FC   size: 460 bytes
 *   source   : cloud/work/ipa-groups/codex_heads_A2/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/frontend/pause_menu_draw.c. */
#include "pp_rt.h"

s32 pp_pause_menu_draw(u32 arg0);

/* pause_menu_draw @ 0x8010B7FC: mechanically ported by port.py */
s32 pp_pause_menu_draw(u32 arg0)
{
    {
        s16 temp_s6;
        s32 var_s4;
        s32 var_a0;
        s32 var_s1;
        s32 var_s2;
        s8 var_v1;
        u32 temp_s0;
        var_v1 = pp_ld_s8(arg0 + 26 * 1u);
        if (var_v1 != 0)
            {
                pp_st_s8(arg0 + 26 * 1u, 0);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
                var_v1 = pp_ld_s8(arg0 + 26 * 1u);
            }
        if (var_v1 != 0)
            {
            }
        else
            {
                pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af((f32)0));
                (s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(13));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                temp_s6 = pp_ld_s16(0x80117280u);
                var_s4 = (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0) * 2 + pp_ld_s16(0x80117282u);
                (s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(10));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                var_s1 = 0;
                var_s2 = 0;
                do
                    {
                        var_a0 = 1;
                        if (var_s1 == pp_ld_s32(0x80149D98u))
                            {
                                var_a0 = 22;
                            }
                        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai((u32)var_a0));
                        temp_s0 = pp_ld_u32((u32)(pp_ld_s32(0x8017A4F0u) + pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 112 * 1u) * 4 + var_s2) + 4 * 1u);
                        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s16)((u32)temp_s6 - ((u32)(s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(temp_s0), pp_ai((u32)-1)) >> 1))), pp_ai((u32)(s16)var_s4), pp_ai(temp_s0));
                        var_s1 = var_s1 + 1;
                        var_s2 = var_s2 + 4;
                        var_s4 = var_s4 + (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
                    }
                while (var_s1 != 8);
                pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
            }
        return 1;
    }
}

PPRet pp_thunk_pause_menu_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pause_menu_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pause_menu_draw = { "pause_menu_draw", 0x8010B7FCu, "i", 'i', 32, pp_thunk_pause_menu_draw, 'g' };
