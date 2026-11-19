/*
 * hwSaveSample — MusyX hardware layer: empty hook, called when a sample gets
 * its first reference. The N64 build has nothing to load; the ROM routine
 * only spills its two arguments.
 *
 * ROM: 0x80014CFC (12 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hwSaveSample(const void *descriptor, const void *data);

/* The original only spills its two arguments into the caller's home slots (MIPS calling convention); there is no sample hardware
 * state to keep. The spill is done by the thunk (the ABI of the registry call), not by the native function. */
void pp_hwSaveSample(const void *descriptor, const void *data)
{
    (void)descriptor;
    (void)data;
}

PPRet pp_thunk_hwSaveSample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    *nat_cell(pp_sp + 0) = a[0].v.i;      /* the caller's home slots of the two arguments */
    *nat_cell(pp_sp + 4) = a[1].v.i;
    pp_hwSaveSample(NULL, NULL);
    return r;
}
const PPPortInfo pp_info_hwSaveSample = { "hwSaveSample", 0x80014CFCu, "ii", 'v', 32, pp_thunk_hwSaveSample, 'o' };
