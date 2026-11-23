/*
 * text_mode_set — sets the text justification words.
 *
 * Stores the first word (horizontal: 0 left, 1 centre, 2 right) at 0x80118E20 and the second (vertical) at 0x80118E24.
 *
 * ROM: 0x800B669C (20 bytes)
 * Native: the two justification words are the globals justify and justify_v of native/types.h.
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_text_mode_set(u32 first, u32 second);

void pp_text_mode_set(u32 first, u32 second)
{
    justify = first;
    justify_v = second;
}
