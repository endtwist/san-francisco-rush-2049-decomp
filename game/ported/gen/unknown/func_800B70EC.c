/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B70EC
 *   ROM addr : 0x800B70EC   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B70EC.c (byte-matched; lock src/blob/func_800B70EC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B70EC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B70EC(s16 arg0, s16 arg1);

/* func_800B70EC @ 0x800B70EC: mechanically ported by port.py */
void pp_func_800B70EC(s16 arg0, s16 arg1)
{
    {
        if ((((s32)(arg0)) != (-32768)))
            {
                pp_st_s16(0x80149D92u, arg0);
            }
        if ((((s32)(arg1)) != (-32768)))
            {
                pp_st_s16(0x80149D9Eu, arg1);
            }
    }
}

PPRet pp_thunk_func_800B70EC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B70EC((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B70EC = { "func_800B70EC", 0x800B70ECu, "ii", 'v', 32, pp_thunk_func_800B70EC, 'g' };
