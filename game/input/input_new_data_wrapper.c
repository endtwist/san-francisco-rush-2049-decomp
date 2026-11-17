/*
 * input_new_data_wrapper — changes the state byte of a sprite slot and refreshes it.
 *
 * arg0 points at a HUD blit record, arg1 is the new value for its byte at +26. When the value differs it is
 * stored and UpdateBlit (0x80094EC8) copies the record into the sprite slot table; the (new) byte is returned.
 *
 * ROM: 0x80094F88 (60 bytes)
 */
#include "pp_rt.h"

s8 pp_input_new_data_wrapper(u32 arg0, s32 arg1);

s8 pp_input_new_data_wrapper(u32 arg0, s32 arg1)
{
    {
        if (arg1 != pp_ld_s8(arg0 + 26 * 1u))
            {
                pp_st_s8(arg0 + 26 * 1u, (s8)arg1);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
            }
        return pp_ld_s8(arg0 + 26 * 1u);
    }
}

PPRet pp_thunk_input_new_data_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_input_new_data_wrapper(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_input_new_data_wrapper = { "input_new_data_wrapper", 0x80094F88u, "ii", 'i', 8, pp_thunk_input_new_data_wrapper, 'g' };
