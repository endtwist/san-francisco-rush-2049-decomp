/*
 * listener_position_set — copies stored poly and vertex data back for all
 * moving-collision records with a given tag.
 *
 * The records are 32 bytes each at *0x801525EC (count in the halfword
 * 0x8015267C). For each record whose id (+0) equals the argument, 18 bytes at
 * record +4 are copied to byte 4 of its 24-byte entry in the poly table
 * (g_polys, entry index at +2) and 8 bytes at record +24 to its entry in the
 * vertex table (g_verts, entry index at +22).
 *
 * ROM: 0x800B2D20 (216 bytes)
 */
#include "pp_rt.h"

void pp_listener_position_set(s32 arg0);

void pp_listener_position_set(s32 arg0)
{
    {
        s32 var_s0;
        s32 var_s1;
        s32 new_var;
        var_s0 = pp_ld_s32(0x801525ECu);
        var_s1 = 0;
        if (pp_ld_u16(0x8015267Cu) > 0)
            {
                do
                    {
                        if (arg0 == pp_ld_u16((u32)var_s0 + 0 * 1u))
                            {
                                (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(pp_ld_s32(0x801497F8u) + pp_ld_u16((u32)var_s0 + 2 * 1u) * 24 + (new_var = 4))), pp_ai((u32)(var_s0 + new_var)), pp_ai(18));
                                (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(pp_ld_u16((u32)var_s0 + 22 * 1u) * 8 + pp_ld_s32(0x8015201Cu))), pp_ai((u32)(var_s0 + 24)), pp_ai(8));
                            }
                        var_s1 = var_s1 + 1;
                        var_s0 = var_s0 + 32;
                    }
                while (var_s1 < pp_ld_u16(0x8015267Cu));
            }
    }
}

PPRet pp_thunk_listener_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_listener_position_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_listener_position_set = { "listener_position_set", 0x800B2D20u, "i", 'v', 32, pp_thunk_listener_position_set, 'g' };
