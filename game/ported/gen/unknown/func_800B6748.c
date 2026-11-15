/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B6748
 *   ROM addr : 0x800B6748   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_defaults_a16/group.c (byte-matched; lock src/blob/groups/codex_defaults_a16/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B6748.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B6748(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant);

/* func_800B6748 @ 0x800B6748: mechanically ported by port.py */
void pp_func_800B6748(u32 rgba, u32 amount, u32 x, u32 y, u32 bank, u32 mode, u32 variant)
{
    {
        pp_st_u8((rgba + (u32)(0) * 1u), pp_st_u8((rgba + (u32)(1) * 1u), pp_st_u8((rgba + (u32)(2) * 1u), ((u8)(230)))));
        pp_st_u8((rgba + (u32)(3) * 1u), ((u8)(255)));
        pp_st_f32(amount, (-0x1.0000000000000p+0f));
        pp_st_s16(x, ((s16)(0)));
        pp_st_s16(y, ((s16)(0)));
        pp_st_s8(bank, ((s8)((-1))));
        pp_st_s8(mode, ((s8)((-1))));
        pp_st_s8(variant, ((s8)((-1))));
    }
}

PPRet pp_thunk_func_800B6748(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B6748((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i, (u32)a[5].v.i, (u32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B6748 = { "func_800B6748", 0x800B6748u, "iiiiiii", 'v', 32, pp_thunk_func_800B6748, 'g' };
