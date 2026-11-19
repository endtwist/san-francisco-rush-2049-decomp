/*
 * dataInitStack — MusyX: resets the sound group stack pointer (u16 at
 * 0x80038390) to 0.
 *
 * ROM: 0x80014E10 (12 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_dataInitStack(void);

void pp_dataInitStack(void)
{
    snd_group_stack.count = 0;
}

PPRet pp_thunk_dataInitStack(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dataInitStack();
    return r;
}
const PPPortInfo pp_info_dataInitStack = { "dataInitStack", 0x80014E10u, "", 'v', 32, pp_thunk_dataInitStack, 'g' };
