/*
 * text_scale_get — returns the pulse amount at 0x8017A630.
 *
 * ROM: 0x800BEA30 (12 bytes)
 * Native: the pulse amount is the global text_pulse of native/types.h.
 */
#include "pp_rt.h"
#include "native/types.h"

f32 pp_text_scale_get(void);

f32 pp_text_scale_get(void)
{
    return text_pulse;
}
