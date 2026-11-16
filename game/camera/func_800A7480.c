/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800A7480   ROM addr : 0x800A7480   size: 136 bytes
 *   source   : cloud/work/near-miss/func_800A7480/base.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_800A7480.c. */
#include "pp_rt.h"

void pp_func_800A7480(s16 arg0, s16 arg1, s8 arg2, s8 arg3, u8 arg4, u8 arg5, s32 arg6);

/* func_800A7480 @ 0x800A7480: mechanically ported by port.py */
void pp_func_800A7480(s16 arg0, s16 arg1, s8 arg2, s8 arg3, u8 arg4, u8 arg5, s32 arg6)
{
    {
        u32 temp_v0;
        s32 temp_t2;
        (temp_v0 = (u32)(((u32)(((u32)((((u32)(((arg6 * 72))) * 1u + (u32)((((u32)((0x8017A510u)))))))))))));
        do
            {
                pp_st_s16((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(64) * 1u))))), arg0);
                (arg0++);
                (arg0--);
                pp_st_s16((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(66) * 1u))))), arg1);
                pp_st_s8((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(68) * 1u))))), arg2);
                pp_st_s8((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(69) * 1u))))), arg3);
                pp_st_u8((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(70) * 1u))))), arg4);
                pp_st_u8((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(71) * 1u))))), arg5);
            }
        while (0);
        (temp_t2 = (s32)((((((((((((((s32)(arg2)) << 8)) & 63488)) | ((((((s32)(arg3)) * 8)) & 1984)))) | (((((((s32)(arg4))) >> 2)) & 62)))) | 1)) & 65535)));
        pp_st_s32(0x80124FC8u, (((temp_t2 << 16)) | temp_t2));
    }
}

PPRet pp_thunk_func_800A7480(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A7480((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i, (u8)a[4].v.i, (u8)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A7480 = { "func_800A7480", 0x800A7480u, "iiiiiii", 'v', 32, pp_thunk_func_800A7480, 'g' };
