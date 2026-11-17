/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : view_fog_set   ROM addr : 0x800A7480   size: 136 bytes
 *   source   : cloud/work/near-miss/view_fog_set/base.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/camera/view_fog_set.c. */
#include "pp_rt.h"

void pp_view_fog_set(s16 arg0, s16 arg1, s8 arg2, s8 arg3, u8 arg4, u8 arg5, s32 arg6);

/* view_fog_set @ 0x800A7480: mechanically ported by port.py */
void pp_view_fog_set(s16 arg0, s16 arg1, s8 arg2, s8 arg3, u8 arg4, u8 arg5, s32 arg6)
{
    {
        u32 temp_v0;
        s32 temp_t2;
        temp_v0 = (u32)(arg6 * 72) * 1u + 0x8017A510u;
        do
            {
                pp_st_s16(temp_v0 + 64 * 1u, arg0);
                arg0++;
                arg0--;
                pp_st_s16(temp_v0 + 66 * 1u, arg1);
                pp_st_s8(temp_v0 + 68 * 1u, arg2);
                pp_st_s8(temp_v0 + 69 * 1u, arg3);
                pp_st_u8(temp_v0 + 70 * 1u, arg4);
                pp_st_u8(temp_v0 + 71 * 1u, arg5);
            }
        while (0);
        temp_t2 = (((arg2 << 8) & 63488) | ((arg3 * 8) & 1984) | ((arg4 >> 2) & 62) | 1) & 65535;
        pp_st_s32(0x80124FC8u, (temp_t2 << 16) | temp_t2);
    }
}

PPRet pp_thunk_view_fog_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_fog_set((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_view_fog_set = { "view_fog_set", 0x800A7480u, "iiiiiii", 'v', 32, pp_thunk_view_fog_set, 'g' };
