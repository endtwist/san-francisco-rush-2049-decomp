/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A7428
 *   ROM addr : 0x800A7428   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A7428.c (byte-matched; lock src/blob/func_800A7428.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/func_800A7428.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A7428(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5, s32 arg6);

/* func_800A7428 @ 0x800A7428: mechanically ported by port.py */
void pp_func_800A7428(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5, s32 arg6)
{
    {
        u32 temp_v0;
        temp_v0 = (u32)(arg6 * 72) * 1u + 0x8017A510u;
        pp_st_u16(arg0, pp_ld_u16(temp_v0 + 64 * 1u));
        pp_st_u16(arg1, pp_ld_u16(temp_v0 + 66 * 1u));
        pp_st_u8(arg2, pp_ld_u8(temp_v0 + 68 * 1u));
        pp_st_u8(arg3, pp_ld_u8(temp_v0 + 69 * 1u));
        pp_st_u8(arg4, pp_ld_u8(temp_v0 + 70 * 1u));
        pp_st_u8(arg5, pp_ld_u8(temp_v0 + 71 * 1u));
    }
}

PPRet pp_thunk_func_800A7428(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A7428(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A7428 = { "func_800A7428", 0x800A7428u, "iiiiiii", 'v', 32, pp_thunk_func_800A7428, 'g' };
