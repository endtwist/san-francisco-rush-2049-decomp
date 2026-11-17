/*
 * view_fog_get — reads a view's fog settings.
 *
 * Copies the fog range (s16 +64 and +66) and the fog RGBA (+68 to +71) of view
 * descriptor 0x8017A510 + i * 72 to six output pointers.
 *
 * ROM: 0x800A7428 (88 bytes)
 */
#include "pp_rt.h"

void pp_view_fog_get(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5, s32 arg6);

/* view_fog_get @ 0x800A7428 */
void pp_view_fog_get(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5, s32 arg6)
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

PPRet pp_thunk_view_fog_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_fog_get(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_view_fog_get = { "view_fog_get", 0x800A7428u, "iiiiiii", 'v', 32, pp_thunk_view_fog_get, 'g' };
