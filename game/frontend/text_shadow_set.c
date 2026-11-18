/*
 * text_shadow_set — sets the shadow colours of the text.
 *
 * Copies the two 4-byte colours passed in to 0x80118E28 and 0x80118E2C.
 *
 * ROM: 0x800BEA3C (28 bytes)
 * Native: the two colours arrive as words and are the globals text_80118E28.shadow_color_a / shadow_color_b (the frame copy of the original is gone).
 */
#include "pp_rt.h"
#include "native/types.h"

void pp_text_shadow_set(u32 first, u32 second);

void pp_text_shadow_set(u32 first, u32 second)
{
    text_80118E28.shadow_color_a = first;
    text_80118E28.shadow_color_b = second;
}

PPRet pp_thunk_text_shadow_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_shadow_set(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_shadow_set = { "text_shadow_set", 0x800BEA3Cu, "ii", 'v', 32, pp_thunk_text_shadow_set, 'g' };
