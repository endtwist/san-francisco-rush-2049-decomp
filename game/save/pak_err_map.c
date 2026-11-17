/*
 * pak_err_map — maps a libultra pak error code to the game's pak error.
 *
 * 0->0, 1->2, 2->3, 3->4, 4->5, 5->7, 6->9, 7->6, 8->6, 9->8, 10 and 11
 * ->10, anything else ->15.
 *
 * ROM: 0x800A1E94 (132 bytes)
 */
#include "pp_rt.h"

s32 pp_pak_err_map(s32 error);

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
