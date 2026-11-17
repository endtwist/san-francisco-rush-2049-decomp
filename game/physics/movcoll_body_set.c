/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : movcoll_body_set
 *   ROM addr : 0x800AB750   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800AB750.c (byte-matched; lock src/blob/func_800AB750.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/movcoll_body_set.c (see docs/058). */
#include "pp_rt.h"

void pp_movcoll_body_set(s32 arg0, u32 arg1, u32 arg2, u32 arg3);

/* movcoll_body_set @ 0x800AB750: mechanically ported by port.py */
void pp_movcoll_body_set(s32 arg0, u32 arg1, u32 arg2, u32 arg3)
{
    {
        u32 p;
        u32 q;
        p = (u32)((arg0 << 6) + pp_ld_s32(0x80150F38u));
        q = arg1;
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(arg3), pp_ai(p + 4 * 1u));
        pp_st_f32(p + (u32)pp_div_s32(40, 4) * 4u, pp_ld_f32(arg2 + 0 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(44, 4) * 4u, pp_ld_f32(arg2 + 1 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(48, 4) * 4u, pp_ld_f32(arg2 + 2 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(52, 4) * 4u, pp_ld_f32(q + 0 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(56, 4) * 4u, pp_ld_f32(q + 1 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(60, 4) * 4u, pp_ld_f32(q + 2 * 4u));
    }
}

PPRet pp_thunk_movcoll_body_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_movcoll_body_set((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_body_set = { "movcoll_body_set", 0x800AB750u, "iiii", 'v', 32, pp_thunk_movcoll_body_set, 'g' };
