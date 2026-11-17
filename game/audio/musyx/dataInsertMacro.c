/*
 * dataInsertMacro — MusyX: registers a SoundMacro, or takes another
 * reference on one.
 *
 * The macro table (count 0x8003DA20, 8-byte {payload, id, references}
 * entries at 0x8003E228, at most 2048) is sorted by id and indexed by the
 * 512 {count, first} ranges at 0x8003DA28, one per 64 ids. A new macro is
 * inserted at its sorted position under the engine lock, the `first` of
 * every later range is moved up by one, and the call returns 1. An id
 * already present has its reference count incremented and returns 0, as does
 * a full table.
 *
 * ROM: 0x8001671C (636 bytes)
 */
#include "pp_rt.h"

s32 pp_dataInsertMacro(u16 id, u32 payload);

s32 pp_dataInsertMacro(u16 id, u32 payload)
{
    {
        u32 range;
        u32 scan;
        u32 entry;
        s32 first;
        s32 position;
        s32 i;
        s32 j;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        range = 0x8003DA28u + (u32)(id >> 6) * 4u;
        if (pp_ld_u16(range + 0 /*ResourceRange.count*/) == 0)
            {
                first = pp_st_u16(range + 2 /*ResourceRange.first*/, (u16)pp_ld_s32(0x8003DA20u));
                position = first;
            }
        else
            {
                first = pp_ld_u16(range + 2 /*ResourceRange.first*/);
                for (i = 0; i < pp_ld_u16(range + 0 /*ResourceRange.count*/) && pp_ld_u16(0x8003E228u + (u32)(first + i) * 8u + 4 /*ResourceEntry.id*/) < id; ++i)
                    {
                    }
                position = first + i;
                if (i < pp_ld_u16(range + 0 /*ResourceRange.count*/))
                    {
                        entry = 0x8003E228u + (u32)position * 8u;
                        if (pp_ld_u16(entry + 4 /*ResourceEntry.id*/) == id)
                            {
                                ({ u32 _t1 = entry + 6 /*ResourceEntry.references*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _n; });
                                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                                return 0;
                            }
                    }
            }
        if (pp_ld_s32(0x8003DA20u) < 2048)
            {
                for (scan = 0x8003DA28u; scan < 0x8003DA28u + 512 * 4u; ({ u32 _o = scan; scan += 4u; scan; }))
                    {
                        if (first < pp_ld_u16(scan + 2 /*ResourceRange.first*/))
                            {
                                ({ u32 _t2 = scan + 2 /*ResourceRange.first*/; u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _n; });
                            }
                    }
                for (j = pp_ld_s32(0x8003DA20u) - 1; j >= position; --j)
                    {
                        pp_copy(0x8003E228u + (u32)(j + 1) * 8u, 0x8003E228u + (u32)j * 8u, 8u);
                    }
                entry = 0x8003E228u + (u32)position * 8u;
                pp_st_u32(entry + 0 /*ResourceEntry.payload*/, payload);
                pp_st_u16(entry + 4 /*ResourceEntry.id*/, id);
                pp_st_u16(entry + 6 /*ResourceEntry.references*/, 1);
                ({ u32 _t3 = range + 0 /*ResourceRange.count*/; u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _n; });
                ({ u32 _t4 = 0x8003DA20u; s32 _o = pp_ld_s32(_t4); s32 _n = _o + 1; pp_st_s32(_t4, _n); _n; });
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                return 1;
            }
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
        return 0;
    }
}

PPRet pp_thunk_dataInsertMacro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertMacro((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertMacro = { "dataInsertMacro", 0x8001671Cu, "ii", 'i', 32, pp_thunk_dataInsertMacro, 'g' };
