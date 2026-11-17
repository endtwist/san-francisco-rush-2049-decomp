/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : main_menu_input
 *   ROM addr : 0x800DEBAC   size: 224 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_main_menu_input/main_menu_input.c (byte-matched; lock src/blob/groups/frontier_main_menu_input/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/main_menu_input.c (see docs/058). */
#include "pp_rt.h"

void pp_node_hook_noop(u32 node);   /* extern: override in game/frontend/ */
void pp_main_menu_input(u32 node, u32 a, u32 b, u32 c, u32 d);

/* main_menu_input @ 0x800DEBAC: mechanically ported by port.py */
void pp_main_menu_input(u32 node, u32 a, u32 b, u32 c, u32 d)
{
    {
        if (node != (u32)-1)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                pp_node_hook_noop(node);
                pp_st_f32(node + 12 /*Node.a*/ + 0 * 4u, pp_ld_f32(a + 0 * 4u));
                pp_st_f32(node + 12 /*Node.a*/ + 1 * 4u, pp_ld_f32(a + 1 * 4u));
                pp_st_f32(node + 12 /*Node.a*/ + 2 * 4u, pp_ld_f32(a + 2 * 4u));
                pp_st_f32(node + 24 /*Node.b*/ + 0 * 4u, pp_ld_f32(b + 0 * 4u));
                pp_st_f32(node + 24 /*Node.b*/ + 1 * 4u, pp_ld_f32(b + 1 * 4u));
                pp_st_f32(node + 24 /*Node.b*/ + 2 * 4u, pp_ld_f32(b + 2 * 4u));
                pp_st_f32(node + 36 /*Node.c*/ + 0 * 4u, pp_ld_f32(c + 0 * 4u));
                pp_st_f32(node + 36 /*Node.c*/ + 1 * 4u, pp_ld_f32(c + 1 * 4u));
                pp_st_f32(node + 36 /*Node.c*/ + 2 * 4u, pp_ld_f32(c + 2 * 4u));
                pp_st_f32(node + 48 /*Node.d*/ + 0 * 4u, pp_ld_f32(d + 0 * 4u));
                pp_st_f32(node + 48 /*Node.d*/ + 1 * 4u, pp_ld_f32(d + 1 * 4u));
                pp_st_f32(node + 48 /*Node.d*/ + 2 * 4u, pp_ld_f32(d + 2 * 4u));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
            }
    }
}

PPRet pp_thunk_main_menu_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_main_menu_input(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_main_menu_input = { "main_menu_input", 0x800DEBACu, "iiiii", 'v', 32, pp_thunk_main_menu_input, 'g' };
