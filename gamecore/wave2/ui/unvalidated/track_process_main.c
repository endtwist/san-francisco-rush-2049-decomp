/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : track_process_main
 *   ROM addr : 0x800A2D4C   size: 1752 bytes   image: game
 *   source   : SFRush2049-decomp/src/game/game.c : track_process_main (draft_c, slice)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_track_process_main(u32 a0, u32 a1, u32 a2, u32 a3);

/* track_process_main @ 0x800A2D4C: mechanically ported by port.py */
void pp_track_process_main(u32 a0, u32 a1, u32 a2, u32 a3)
{
    {
        s8 initFlag;
        (initFlag = (s8)(((s8)(pp_ld_u8(0x8011194Cu)))));
        if ((((s32)(initFlag)) != 0))
            {
                return;
            }
        pp_st_u8(0x8011194Cu, ((u8)(1)));
    }
}

PPRet pp_thunk_track_process_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_process_main((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_track_process_main = { "track_process_main", 0x800A2D4Cu, "iiii", 'v', 32, pp_thunk_track_process_main, 'g' };
