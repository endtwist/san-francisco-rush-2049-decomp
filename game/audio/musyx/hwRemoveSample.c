/*
 * hwRemoveSample — MusyX hardware layer: empty hook, called when a sample
 * loses its last reference. The N64 build has nothing to unload; the ROM
 * routine only spills its two arguments.
 *
 * ROM: 0x80014D08 (12 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_hwRemoveSample(const void *descriptor, const void *data);

/* The original only spills its two arguments into the caller's home slots (MIPS calling convention); there is no sample hardware
 * state to keep: the function does nothing. */
void pp_hwRemoveSample(const void *descriptor, const void *data)
{
    (void)descriptor;
    (void)data;
}
