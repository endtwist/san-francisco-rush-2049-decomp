/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_err_map
 *   ROM addr : 0x800A1E94   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/codex_pfs_status_c90/pak_err_map.o3.c (byte-matched; lock src/blob/groups/codex_pfs_status_c90/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_err_map.c (see docs/058). */
#include "pp_rt.h"

s32 pp_pak_err_map(s32 error);

/* pak_err_map @ 0x800A1E94: mechanically ported by port.py */
s32 pp_pak_err_map(s32 error)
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

PPRet pp_thunk_pak_err_map(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pak_err_map((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_err_map = { "pak_err_map", 0x800A1E94u, "i", 'i', 32, pp_thunk_pak_err_map, 'g' };
