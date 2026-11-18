/*
 * text_scale_get — returns the pulse amount at 0x8017A630.
 *
 * ROM: 0x800BEA30 (12 bytes)
 * Native: the pulse amount is the global unk_8017A630 of native/types.h.
 */
#include "pp_rt.h"
#include "native/types.h"

f32 pp_text_scale_get(void);

f32 pp_text_scale_get(void)
{
    return unk_8017A630;
}

PPRet pp_thunk_text_scale_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_text_scale_get();
    return r;
}
const PPPortInfo pp_info_text_scale_get = { "text_scale_get", 0x800BEA30u, "", 'f', 32, pp_thunk_text_scale_get, 'g' };
