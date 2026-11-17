/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CCEFC
 *   ROM addr : 0x800CCEFC   size: 348 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_save_options/group.c (byte-matched; lock src/blob/groups/menu_save_options/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/func_800CCEFC.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800CCEFC(u32 h);

/* func_800CCEFC @ 0x800CCEFC: mechanically ported by port.py */
s32 pp_func_800CCEFC(u32 h)
{
    {
        u32 obj;
        u32 data;
        s32 i;
        obj = pp_ld_u32(h);
        if (pp_ld_u32(obj + 44 * 1u) != 0)
            {
                return 1;
            }
        pp_call_v(0x800A2990u, "iii", "drone_set_catchup", 3, pp_ai(pp_ld_u32(obj + 8 * 1u)), pp_ai(0), pp_ai((u32)pp_ld_s32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 64 * 1u)));
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 72 * 1u);
        if (data == 0)
            {
                return 0;
            }
        pp_st_u32(obj + 44 * 1u, data);
        if ((s32)pp_call_i(0x800C7818u, "ii", "draw_speedometer", 2, pp_ai(h), pp_ai(0)) && !(s32)pp_call_i(0x800C7818u, "ii", "draw_speedometer", 2, pp_ai(h), pp_ai(1)))
            {
                return 0;
            }
        pp_call_v(0x800CCE5Cu, "ii", "func_800CCE5C", 2, pp_ai(h), pp_ai(obj + 33 * 1u));
        if ((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai(obj + 20 * 1u), pp_ai(0x801211CCu)) == 0)
            {
                pp_st_s8(0x801164A1u, 1);
                for (i = 1; i < 21; i++)
                    {
                    }
                pp_st_s16(0x801164A4u + 14 * 2u, 1);
                pp_st_s16(0x801164A4u + 15 * 2u, 1);
                pp_st_s16(0x801164A4u + 16 * 2u, 1);
                pp_st_s8(0x801148E4u, 1);
            }
        return 1;
    }
}

PPRet pp_thunk_func_800CCEFC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800CCEFC(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CCEFC = { "func_800CCEFC", 0x800CCEFCu, "i", 'i', 32, pp_thunk_func_800CCEFC, 'g' };
