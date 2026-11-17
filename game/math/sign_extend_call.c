/*
 * sign_extend_call — scene_node_create with the index sign-extended to 16 bits.
 *
 * Calls scene_node_create(value, data, (s16)index, flags) and returns its result.
 * It exists because the ROM passes the third argument through a 16-bit sign
 * extension.
 *
 * ROM: 0x8008E398 (40 bytes)
 */
#include "pp_rt.h"

s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);

/* sign_extend_call @ 0x8008E398 */
s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags)
{
    {
        return (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(value), pp_ai(data), pp_ai((u32)(s16)index), pp_ai(flags));
    }
}

PPRet pp_thunk_sign_extend_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sign_extend_call(a[0].v.i, a[1].v.i, (s32)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sign_extend_call = { "sign_extend_call", 0x8008E398u, "iiii", 'i', 32, pp_thunk_sign_extend_call, 'o' };
