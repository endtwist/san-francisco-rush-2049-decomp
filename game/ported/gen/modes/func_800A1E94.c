/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A1E94
 *   ROM addr : 0x800A1E94   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/codex_pfs_status_c90/func_800A1E94.o3.c (byte-matched; lock src/blob/groups/codex_pfs_status_c90/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A1E94.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800A1E94(s32 error);

/* func_800A1E94 @ 0x800A1E94: mechanically ported by port.py */
s32 pp_func_800A1E94(s32 error)
{
    {
        switch (error)
            {
                case 0:
                    return 0;
                case 1:
                    return 2;
                case 2:
                    return 3;
                case 3:
                    return 4;
                case 4:
                    return 5;
                case 5:
                    return 7;
                case 7:
                    return 6;
                case 8:
                    return 6;
                case 9:
                    return 8;
                case 6:
                    return 9;
                case 10:
                    case 11:
                        return 10;
                default:
                    return 15;
            }
    }
}

PPRet pp_thunk_func_800A1E94(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A1E94((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A1E94 = { "func_800A1E94", 0x800A1E94u, "i", 'i', 32, pp_thunk_func_800A1E94, 'g' };
