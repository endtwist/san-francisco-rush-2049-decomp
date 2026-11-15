/* gamecore/wave2/musyx/overrides/func_80014140.c — the generated port + pp_spin() in its busy wait (final pass lane A,
 * docs/119 sec. 7): the ROM spins on a value another thread changes (lh / bgtzl self on 0x80038362, counted down by the audio thread); the generated empty
 * loop never yields. pp_spin() lets the boot kernel run the other threads; the oracle's spin= models the writer. */
#include "pp_rt.h"

void pp_func_80014140(void);

/* func_80014140 @ 0x80014140: mechanically ported by port.py */
void pp_func_80014140(void)
{
    {
        pp_st_s16(0x80038362u, ((s16)(pp_ld_u16(0x80038292u))));
        while ((((s32)(pp_ld_s16(0x80038362u))) > 0))
            {
                pp_spin();   /* ROM: lh / bgtzl self on 0x80038362, counted down by the audio thread (docs/119) */
            }
        pp_call_v((u32)(pp_ld_u32(0x8003800Cu)), "i", "indirect", 1, pp_ai((u32)(0x80013DECu)));
    }
}

PPRet pp_thunk_func_80014140(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80014140();
    return r;
}
const PPPortInfo pp_info_func_80014140 = { "func_80014140", 0x80014140u, "", 'v', 32, pp_thunk_func_80014140, 'g' };
