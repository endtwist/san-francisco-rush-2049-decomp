/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : main_menu_input
 *   ROM addr : 0x800DEBAC   size: 224 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_main_menu_input/main_menu_input.c (byte-matched; lock src/blob/groups/frontier_main_menu_input/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/main_menu_input.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800D52CC(u32 node);
void pp_main_menu_input(u32 node, u32 a, u32 b, u32 c, u32 d);

static /* func_800D52CC @ 0x800D52CC: mechanically ported by port.py */
void pp_func_800D52CC(u32 node)
{
    {
        if (node)
            {
            }
        /* if (0) block dropped */
    }
}

/* main_menu_input @ 0x800DEBAC: mechanically ported by port.py */
void pp_main_menu_input(u32 node, u32 a, u32 b, u32 c, u32 d)
{
    {
        if ((node != ((u32)((-1)))))
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                pp_func_800D52CC(node);
                pp_st_f32(((node + 12 /*Node.a*/) + (u32)(0) * 4u), pp_ld_f32((a + (u32)(0) * 4u)));
                pp_st_f32(((node + 12 /*Node.a*/) + (u32)(1) * 4u), pp_ld_f32((a + (u32)(1) * 4u)));
                pp_st_f32(((node + 12 /*Node.a*/) + (u32)(2) * 4u), pp_ld_f32((a + (u32)(2) * 4u)));
                pp_st_f32(((node + 24 /*Node.b*/) + (u32)(0) * 4u), pp_ld_f32((b + (u32)(0) * 4u)));
                pp_st_f32(((node + 24 /*Node.b*/) + (u32)(1) * 4u), pp_ld_f32((b + (u32)(1) * 4u)));
                pp_st_f32(((node + 24 /*Node.b*/) + (u32)(2) * 4u), pp_ld_f32((b + (u32)(2) * 4u)));
                pp_st_f32(((node + 36 /*Node.c*/) + (u32)(0) * 4u), pp_ld_f32((c + (u32)(0) * 4u)));
                pp_st_f32(((node + 36 /*Node.c*/) + (u32)(1) * 4u), pp_ld_f32((c + (u32)(1) * 4u)));
                pp_st_f32(((node + 36 /*Node.c*/) + (u32)(2) * 4u), pp_ld_f32((c + (u32)(2) * 4u)));
                pp_st_f32(((node + 48 /*Node.d*/) + (u32)(0) * 4u), pp_ld_f32((d + (u32)(0) * 4u)));
                pp_st_f32(((node + 48 /*Node.d*/) + (u32)(1) * 4u), pp_ld_f32((d + (u32)(1) * 4u)));
                pp_st_f32(((node + 48 /*Node.d*/) + (u32)(2) * 4u), pp_ld_f32((d + (u32)(2) * 4u)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
            }
    }
}

PPRet pp_thunk_main_menu_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_main_menu_input((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_main_menu_input = { "main_menu_input", 0x800DEBACu, "iiiii", 'v', 32, pp_thunk_main_menu_input, 'g' };
