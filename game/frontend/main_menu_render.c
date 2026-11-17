/*
 * main_menu_render — places the node of each player with one.
 *
 * For each of the num_humans (0x8014A108) player records (0x8014A118, 76 bytes) whose node (+0x44) is not -1, calls main_menu_input with the node and the vectors of the player's car model
 * (0x8014A250 + 0x808 * model).
 *
 * ROM: 0x800DEC8C (236 bytes)
 */
#include "pp_rt.h"

void pp_main_menu_render(void);

void pp_main_menu_render(void)
{
    {
        s32 i;
        u32 node;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                if (pp_ld_u32(0x8014A118u + (u32)i * 76u + 68 /*.node*/) != (u32)-1)
                    {
                        node = pp_ld_u32(0x8014A118u + (u32)i * 76u + 68 /*.node*/);
                        pp_call_v(0x800DEBACu, "iiiii", "main_menu_input", 5, pp_ai(node), pp_ai(0x8014A250u + pp_ld_u8(0x8014A118u + (u32)i * 76u + 0 /*.model*/) * 2056u + 556 /*.pos*/), pp_ai(0x801141B0u), pp_ai(0x80150B70u + (u32)i * 152u + 24 /*.b*/), pp_ai(0x80150B70u + (u32)i * 152u + 12 /*.a*/));
                    }
            }
    }
}

PPRet pp_thunk_main_menu_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_main_menu_render();
    return r;
}
const PPPortInfo pp_info_main_menu_render = { "main_menu_render", 0x800DEC8Cu, "", 'v', 32, pp_thunk_main_menu_render, 'g' };
