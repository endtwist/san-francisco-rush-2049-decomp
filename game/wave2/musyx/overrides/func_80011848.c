/* gamecore/wave2/musyx/overrides/func_80011848.c — the generated port + pp_spin() in its busy wait (final pass lane A,
 * docs/119 sec. 7): the ROM spins on a value another thread changes (lbu / bnel self on 0x800382CC, cleared by the audio thread on its exit); the generated empty
 * loop never yields. pp_spin() lets the boot kernel run the other threads; the oracle's spin= models the writer. */
#include "pp_rt.h"

void pp_func_80011848(void);

/* func_80011848 @ 0x80011848: mechanically ported by port.py */
void pp_func_80011848(void)
{
    {
        while ((((s32)(pp_ld_u8(0x800382CCu))) != 0))
            {
                pp_spin();   /* ROM: lbu / bnel self on 0x800382CC, cleared by the audio thread on its exit (docs/119) */
            }
        pp_call_v((u32)(pp_ld_u32(0x8003801Cu)), "i", "indirect", 1, pp_ai((u32)(pp_ld_u32(0x8003802Cu))));
    }
}

PPRet pp_thunk_func_80011848(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80011848();
    return r;
}
const PPPortInfo pp_info_func_80011848 = { "func_80011848", 0x80011848u, "", 'v', 32, pp_thunk_func_80011848, 'g' };
