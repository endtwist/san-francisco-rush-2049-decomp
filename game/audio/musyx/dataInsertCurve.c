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

s32 pp_dataInsertCurve(u16 id, u32 payload);

s32 pp_dataInsertCurve(u16 id, u32 payload)
{
    {
        s32 i;
        s32 j;
        u32 entry;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        for (i = 0; i < pp_ld_s32(0x80038608u) && pp_ld_u16(0x80038610u + (u32)i * 8u + 4 /*ResourceEntry.id*/) < id; ++i)
            {
            }
        if (i < pp_ld_s32(0x80038608u))
            {
                entry = 0x80038610u + (u32)i * 8u;
                if (pp_ld_u16(entry + 4 /*ResourceEntry.id*/) != id)
                    {
                        if (pp_ld_s32(0x80038608u) < 2048)
                            {
                                for (j = pp_ld_s32(0x80038608u) - 1; j >= i; --j)
                                    {
                                        pp_copy(0x80038610u + (u32)(j + 1) * 8u, 0x80038610u + (u32)j * 8u, 8u);
                                    }
                                pp_st_s32(0x80038608u, pp_ld_s32(0x80038608u) + 1);
                            }
                        else
                            {
                                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                                return 0;
                            }
                    }
                else
                    {
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        pp_st_u16(entry + 6 /*ResourceEntry.references*/, (u16)(pp_ld_u16(entry + 6 /*ResourceEntry.references*/) + 1));
                        return 0;
                    }
            }
        else
            if (pp_ld_s32(0x80038608u) < 2048)
                {
                    entry = 0x80038610u + (u32)i * 8u;
                    pp_st_s32(0x80038608u, pp_ld_s32(0x80038608u) + 1);
                }
            else
                {
                    pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                    return 0;
                }
        pp_st_u32(entry + 0 /*ResourceEntry.payload*/, payload);
        pp_st_u16(entry + 4 /*ResourceEntry.id*/, id);
        pp_st_u16(entry + 6 /*ResourceEntry.references*/, 1);
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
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
