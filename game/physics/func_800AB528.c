/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AB528
 *   ROM addr : 0x800AB528   size: 20 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800AB528.c (byte-matched; lock src/blob/func_800AB528.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AB528.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AB528(void);

/* func_800AB528 @ 0x800AB528: mechanically ported by port.py */
void pp_func_800AB528(void)
{
    {
        pp_st_s32(0x80149818u, 0);
        pp_st_s32(0x80149B80u, 0);
    }
}

PPRet pp_thunk_func_800AB528(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AB528();
    return r;
}
const PPPortInfo pp_info_func_800AB528 = { "func_800AB528", 0x800AB528u, "", 'v', 32, pp_thunk_func_800AB528, 'g' };
