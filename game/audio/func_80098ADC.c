/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80098ADC
 *   ROM addr : 0x80098ADC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80098ADC.c (byte-matched; lock src/blob/func_80098ADC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80098ADC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80098ADC(void);

/* func_80098ADC @ 0x80098ADC: mechanically ported by port.py */
void pp_func_80098ADC(void)
{
    {
    }
}

PPRet pp_thunk_func_80098ADC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80098ADC();
    return r;
}
const PPPortInfo pp_info_func_80098ADC = { "func_80098ADC", 0x80098ADCu, "", 'v', 32, pp_thunk_func_80098ADC, 'g' };
