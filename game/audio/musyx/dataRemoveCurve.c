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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

s32 pp_dataRemoveCurve(u16 id);

s32 pp_dataRemoveCurve(u16 id)
{
    {
        s32 i;
        s32 j;
        hwDisableIrq();
        for (i = 0; i < LD(data_registry.curve_count) && id != LD(arr_80038610, i, id); i++)
            {
            }
        if (i != LD(data_registry.curve_count))
            {
                if (({ u32 _t1 = 0x80038610u + (u32)i * 8u + 6 /*.references*/; u16 _o = LDR(data_registry_118, _t1, references); u16 _n = (u16)(_o - 1); STR(data_registry_118, _t1, references, _n); _n; }) == 0)
                    {
                        for (j = i + 1; j < LD(data_registry.curve_count); j++)
                            {
                                pp_copy(0x80038610u + (u32)(j - 1) * 8u, 0x80038610u + (u32)j * 8u, 8u);
                            }
                        ST(data_registry.curve_count, LD(data_registry.curve_count) - 1);
                        hwEnableIrq();
                        return 1;
                    }
            }
        hwEnableIrq();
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
