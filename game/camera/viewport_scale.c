/*
 * viewport_scale — scales every view's bounds by x and y.
 *
 * For each view descriptor (72 bytes at 0x8017A510, count in the byte 0x80146204)
 * the first and third bounds halfwords and the float fields +36 and +44 are
 * multiplied by x; the second and fourth halfwords and +40 and +48 by y.
 *
 * ROM: 0x800A7508 (808 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_viewport_scale(f32 x, f32 y);

/* viewport_scale @ 0x800A7508 */
void pp_viewport_scale(f32 x, f32 y)
{
    {
        s32 i;
        u32 record;
        for (i = 0; i < LD(nviews); i++)
            {
                record = 0x8017A510u + (u32)i * 72u;
                pp_st_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 0 * 2u, (u16)pp_f2i_u32((f32)(u32)pp_ld_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 0 * 2u) * x));
                pp_st_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 2 * 2u, (u16)pp_f2i_u32((f32)(u32)pp_ld_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 2 * 2u) * x));
                pp_st_f32(record + 36 /*Record.x0*/, pp_ld_f32(record + 36 /*Record.x0*/) * x);
                pp_st_f32(record + 44 /*Record.x1*/, pp_ld_f32(record + 44 /*Record.x1*/) * x);
                pp_st_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 1 * 2u, (u16)pp_f2i_u32((f32)(u32)pp_ld_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 1 * 2u) * y));
                pp_st_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 3 * 2u, (u16)pp_f2i_u32((f32)(u32)pp_ld_u16(pp_ld_u32(record + 4 /*Record.bounds*/) + 3 * 2u) * y));
                pp_st_f32(record + 40 /*Record.y0*/, pp_ld_f32(record + 40 /*Record.y0*/) * y);
                pp_st_f32(record + 48 /*Record.y1*/, pp_ld_f32(record + 48 /*Record.y1*/) * y);
            }
    }
}

PPRet pp_thunk_viewport_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_viewport_scale(a[0].v.f, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_viewport_scale = { "viewport_scale", 0x800A7508u, "ff", 'v', 32, pp_thunk_viewport_scale, 'g' };
