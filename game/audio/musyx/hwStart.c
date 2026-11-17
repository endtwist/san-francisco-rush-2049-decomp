/*
 * hwStart — MusyX hardware layer: starts voice `index` (hw_voice_activate).
 *
 * ROM: 0x800149BC (32 bytes)
 */
#include "pp_rt.h"

void pp_hwStart(u32 index);

void pp_hwStart(u32 index)
{
    {
        pp_call_v(0x80011C84u, "i", "hw_voice_activate", 1, pp_ai((u16)index));
    }
}

PPRet pp_thunk_hwStart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwStart(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwStart = { "hwStart", 0x800149BCu, "i", 'v', 32, pp_thunk_hwStart, 'g' };
