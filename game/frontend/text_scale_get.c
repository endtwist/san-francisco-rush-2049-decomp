/*
 * text_scale_get — returns the pulse amount text_pulse.
 *
 * ROM: 0x800BEA30 (12 bytes)
 */
#include "native/types.h"

f32 pp_text_scale_get(void)
{
    return text_pulse;
}
