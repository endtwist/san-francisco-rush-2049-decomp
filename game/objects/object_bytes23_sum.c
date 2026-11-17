/*
 * object_bytes23_sum — adds two small values.
 *
 * Returns the sum of the results of object_type_byte2_get and
 * object_type_byte3_get, as a 16-bit value.
 *
 * ROM: 0x800B7128 (72 bytes)
 */
#include "pp_rt.h"

s16 pp_object_bytes23_sum(void);

/* object_bytes23_sum @ 0x800B7128 */
s16 pp_object_bytes23_sum(void)
{
    {
        u8 first;
        first = (u8)pp_call_i(0x800B3F00u, "", "object_type_byte2_get", 0);
        return (s16)(first + (u8)pp_call_i(0x800B3F28u, "", "object_type_byte3_get", 0));
    }
}

PPRet pp_thunk_object_bytes23_sum(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_object_bytes23_sum();
    return r;
}
const PPPortInfo pp_info_object_bytes23_sum = { "object_bytes23_sum", 0x800B7128u, "", 'i', 16, pp_thunk_object_bytes23_sum, 'g' };
