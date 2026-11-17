/*
 * dataRemoveCurve — MusyX: drops a reference on a curve.
 *
 * Under the engine lock, decrements the curve's reference count; when it
 * reaches 0 the entry is removed from the sorted table (0x80038610) by
 * shifting the rest down. Returns 1 only if the entry was removed, otherwise
 * 0.
 *
 * ROM: 0x80015F28 (308 bytes)
 */
#include "pp_rt.h"

s32 pp_dataRemoveCurve(u16 id);

s32 pp_dataRemoveCurve(u16 id)
{
    {
        s32 i;
        s32 j;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        for (i = 0; i < pp_ld_s32(0x80038608u) && id != pp_ld_u16(0x80038610u + (u32)i * 8u + 4 /*.id*/); i++)
            {
            }
        if (i != pp_ld_s32(0x80038608u))
            {
                if (({ u32 _t1 = 0x80038610u + (u32)i * 8u + 6 /*.references*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o - 1); pp_st_u16(_t1, _n); _n; }) == 0)
                    {
                        for (j = i + 1; j < pp_ld_s32(0x80038608u); j++)
                            {
                                pp_copy(0x80038610u + (u32)(j - 1) * 8u, 0x80038610u + (u32)j * 8u, 8u);
                            }
                        pp_st_s32(0x80038608u, pp_ld_s32(0x80038608u) - 1);
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        return 1;
                    }
            }
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
        return 0;
    }
}

PPRet pp_thunk_dataRemoveCurve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveCurve((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveCurve = { "dataRemoveCurve", 0x80015F28u, "i", 'i', 32, pp_thunk_dataRemoveCurve, 'g' };
