/*
 * text_mode_set — sets the text justification words.
 *
 * Stores the first word (horizontal: 0 left, 1 centre, 2 right) at 0x80118E20 and the second (vertical) at 0x80118E24.
 *
 * ROM: 0x800B669C (20 bytes)
 */
#include "pp_rt.h"

void pp_text_mode_set(u32 first, u32 second);

void pp_text_mode_set(u32 first, u32 second)
{
    {
        u32 p = 0x80118E20u;
        pp_st_u32(p + 0 /*.first*/, first);
        pp_st_u32(p + 4 /*.second*/, second);
    }
}

PPRet pp_thunk_text_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_text_mode_set(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_text_mode_set = { "text_mode_set", 0x800B669Cu, "ii", 'v', 32, pp_thunk_text_mode_set, 'g' };
