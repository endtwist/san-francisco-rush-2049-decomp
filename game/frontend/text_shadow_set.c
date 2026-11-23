/*
 * text_shadow_set — sets the shadow colours of the text.
 *
 * Stores the two 4-byte colours passed in as text_shadow.shadow_color_a and shadow_color_b.
 *
 * ROM: 0x800BEA3C (28 bytes)
 */
#include "native/types.h"

void pp_text_shadow_set(u32 first, u32 second)
{
    text_shadow.shadow_color_a = first;
    text_shadow.shadow_color_b = second;
}
