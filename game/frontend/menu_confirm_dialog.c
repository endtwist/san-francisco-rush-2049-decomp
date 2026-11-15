/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_confirm_dialog
 *   ROM addr : 0x800CD544   size: 412 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_confirm_dialog.c (byte-matched; lock src/blob/menu_confirm_dialog.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_confirm_dialog.c (see docs/058). */
#include "pp_rt.h"

s32 pp_menu_confirm_dialog(u32 arg0);

/* menu_confirm_dialog @ 0x800CD544: mechanically ported by port.py */
s32 pp_menu_confirm_dialog(u32 arg0)
{
    {
        s32 temp_s1;
        if ((((s32)pp_call_i(0x800CCEFCu, "i", "func_800CCEFC", 1, pp_ai((u32)(arg0)))) == 0))
            {
                return 0;
            }
        (temp_s1 = (s32)(pp_ld_s32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((44)) * 1u))))))));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((temp_s1 + 140)))))), pp_ai((u32)(0)), pp_ai((u32)(1152u)));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((temp_s1 + 140)))))), pp_ai((u32)(1152)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((temp_s1 + 1292)))))), pp_ai((u32)(0)), pp_ai((u32)(256u)));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((temp_s1 + 1292)))))), pp_ai((u32)(256)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((temp_s1 + 1548)))))), pp_ai((u32)(0)), pp_ai((u32)(96u)));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((temp_s1 + 1548)))))), pp_ai((u32)(96)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((temp_s1 + 1644)))))), pp_ai((u32)(0)), pp_ai((u32)(24u)));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((temp_s1 + 1644)))))), pp_ai((u32)(24)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((temp_s1 + 1668)))))), pp_ai((u32)(0)), pp_ai((u32)(112u)));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((temp_s1 + 1668)))))), pp_ai((u32)(112)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(((temp_s1 + 1780)))))), pp_ai((u32)(0)), pp_ai((u32)(76u)));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((temp_s1 + 1780)))))), pp_ai((u32)(76)));
        if ((((s32)(((s8)pp_call_i(0x800A2378u, "ii", "MaxPathZeroControls", 2, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))), pp_ai((u32)(0)))))) == 0))
            {
                ((s32)pp_call_i(0x800C7308u, "i", "object_render_cleanup", 1, pp_ai((u32)(arg0))));
                return 0;
            }
        pp_call_v(0x80094A54u, "i", "audio_channel_priority", 1, pp_ai((u32)(((s32)(arg0)))));
        ((s32)pp_call_i(0x800A21A4u, "ii", "track_collision_setup", 2, pp_ai((u32)(((s32)(pp_ld_u8(((u32)((((u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((8)) * 1u))))))))) + (u32)((16)) * 1u))))))))), pp_ai((u32)(1))));
        return 1;
    }
}

PPRet pp_thunk_menu_confirm_dialog(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_menu_confirm_dialog((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_confirm_dialog = { "menu_confirm_dialog", 0x800CD544u, "i", 'i', 32, pp_thunk_menu_confirm_dialog, 'g' };
