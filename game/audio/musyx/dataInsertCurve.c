/*
 * dataInsertCurve — MusyX: registers a curve, or takes another reference on
 * one.
 *
 * Keeps the curve table (count 0x80038608, 8-byte {payload, id, references}
 * entries at 0x80038610, at most 2048) sorted by id under the engine lock. A
 * new id is inserted at its sorted position with one reference and the call
 * returns 1. An id already present just gets its reference count incremented
 * and returns 0, as does a full table.
 *
 * ROM: 0x80015D68 (448 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_dataInsertCurve(u16 id, u32 payload);

s32 pp_dataInsertCurve(u16 id, u32 payload)
{
    {
        s32 i;
        s32 j;
        u32 entry;
        hwDisableIrq();
        for (i = 0; i < LD(data_registry.curve_count) && LD(arr_80038610, i, id) < id; ++i)
            {
            }
        if (i < LD(data_registry.curve_count))
            {
                entry = 0x80038610u + (u32)i * 8u;
                if (pp_ld_u16(entry + 4 /*ResourceEntry.id*/) != id)
                    {
                        if (LD(data_registry.curve_count) < 2048)
                            {
                                for (j = LD(data_registry.curve_count) - 1; j >= i; --j)
                                    {
                                        pp_copy(0x80038610u + (u32)(j + 1) * 8u, 0x80038610u + (u32)j * 8u, 8u);
                                    }
                                ST(data_registry.curve_count, LD(data_registry.curve_count) + 1);
                            }
                        else
                            {
                                hwEnableIrq();
                                return 0;
                            }
                    }
                else
                    {
                        hwEnableIrq();
                        pp_st_u16(entry + 6 /*ResourceEntry.references*/, (u16)(pp_ld_u16(entry + 6 /*ResourceEntry.references*/) + 1));
                        return 0;
                    }
            }
        else
            if (LD(data_registry.curve_count) < 2048)
                {
                    entry = 0x80038610u + (u32)i * 8u;
                    ST(data_registry.curve_count, LD(data_registry.curve_count) + 1);
                }
            else
                {
                    hwEnableIrq();
                    return 0;
                }
        pp_st_u32(entry + 0 /*ResourceEntry.payload*/, payload);
        pp_st_u16(entry + 4 /*ResourceEntry.id*/, id);
        pp_st_u16(entry + 6 /*ResourceEntry.references*/, 1);
        hwEnableIrq();
        return 1;
    }
}

PPRet pp_thunk_dataInsertCurve(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertCurve((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertCurve = { "dataInsertCurve", 0x80015D68u, "ii", 'i', 32, pp_thunk_dataInsertCurve, 'g' };
