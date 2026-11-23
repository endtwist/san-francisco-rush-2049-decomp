/*
 * dataInitStack — MusyX: resets the sound group stack depth
 * (snd_group_stack.count) to 0.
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
