/*
 * object_bytes23_sum — adds two small values.
 *
 * Returns the sum of the results of text_glyph_height and
 * object_type_byte3_get, as a 16-bit value.
 *
 * ROM: 0x800B7128 (72 bytes)
 */
#include "pp_rt.h"
u8 pp_text_glyph_height(void);
u8 pp_object_type_byte3_get(void);

s16 pp_object_bytes23_sum(void);

/* object_bytes23_sum @ 0x800B7128 */
s16 pp_object_bytes23_sum(void)
{
    {
        u8 first;
        first = pp_text_glyph_height();
        return (s16)(first + pp_object_type_byte3_get());
    }
}

PPRet pp_thunk_object_bytes23_sum(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_object_bytes23_sum();
    return r;
}
const PPPortInfo pp_info_object_bytes23_sum = { "object_bytes23_sum", 0x800B7128u, "", 'i', 16, pp_thunk_object_bytes23_sum, 'g' };
