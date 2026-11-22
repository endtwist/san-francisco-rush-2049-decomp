/*
 * hwSaveSample — MusyX hardware layer: empty hook, called when a sample gets
 * its first reference. The N64 build has nothing to load; the ROM routine
 * only spills its two arguments.
 *
 * ROM: 0x80014CFC (12 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_hwSaveSample(const void *descriptor, const void *data);

/* The original only spills its two arguments into the caller's home slots (MIPS calling convention); there is no sample hardware
 * state to keep: the function does nothing. */
void pp_hwSaveSample(const void *descriptor, const void *data)
{
    (void)descriptor;
    (void)data;
}
