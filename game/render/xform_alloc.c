/*
 * xform_alloc — allocates a transform record from the pool.
 *
 * Takes the next 48-byte transform record from the pool at 0x8015F740. The
 * count at 0x80156BAC is incremented first and used as the index, and the
 * high-water mark 0x80156BD0 follows it. The record's position (+36..+44) is
 * zeroed and the 36-byte identity matrix at 0x8011418C is copied into it
 * (through 0x8008D6B0). Returns the record's address.
 *
 * ROM: 0x800A7D6C (132 bytes)
 */
#include "pp_rt.h"

u32 pp_xform_alloc(void);

u32 pp_xform_alloc(void)
{
    {
        u32 e;
        pp_st_s32(0x80156BACu, pp_ld_s32(0x80156BACu) + 1);
        if (pp_ld_s32(0x80156BD0u) < pp_ld_s32(0x80156BACu))
            {
                pp_st_s32(0x80156BD0u, pp_ld_s32(0x80156BACu));
            }
        e = 0x8015F740u + (u32)pp_ld_s32(0x80156BACu) * 48u;
        pp_st_f32(e + 36 /*.f24*/, 0.0f);
        pp_st_f32(e + 40 /*.f28*/, 0.0f);
        pp_st_f32(e + 44 /*.f2C*/, 0.0f);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(e));
        return e;
    }
}

PPRet pp_thunk_xform_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_xform_alloc();
    return r;
}
const PPPortInfo pp_info_xform_alloc = { "xform_alloc", 0x800A7D6Cu, "", 'i', 32, pp_thunk_xform_alloc, 'g' };
