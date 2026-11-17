/*
 * dataInsertSDir — MusyX: registers a sample directory.
 *
 * Adds {records, base, count} to the directory table (count 0x800385A0,
 * 12-byte entries at 0x800385A8, at most 8), where count is the number of
 * 28-byte records before the 0xFFFF terminator, and clears every record's
 * reference count. Returns 1 if the directory was added or was already
 * registered, 0 if the table is full.
 *
 * ROM: 0x8001605C (324 bytes)
 */
#include "pp_rt.h"

s32 pp_dataInsertSDir(u32 records, u32 base);

s32 pp_dataInsertSDir(u32 records, u32 base)
{
    {
        s32 index;
        u16 count;
        u16 i;
        u32 entry;
        for (index = 0; index < pp_ld_s32(0x800385A0u) && pp_ld_u32(0x800385A8u + (u32)index * 12u + 0 /*RegisteredSamples.records*/) != records; ++index)
            {
            }
        if (index == pp_ld_s32(0x800385A0u))
            {
                if (pp_ld_s32(0x800385A0u) < 8)
                    {
                        count = 0;
                        entry = records;
                        while (pp_ld_u16(entry + 0 /*SampleRecord.identifier*/) != 65535)
                            {
                                ++count;
                                ({ u32 _o = entry; entry += 28u; entry; });
                            }
                        entry = records;
                        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                        pp_st_u32(0x800385A8u + (u32)pp_ld_s32(0x800385A0u) * 12u + 0 /*RegisteredSamples.records*/, records);
                        pp_st_u32(0x800385A8u + (u32)pp_ld_s32(0x800385A0u) * 12u + 4 /*RegisteredSamples.base*/, base);
                        pp_st_u16(0x800385A8u + (u32)pp_ld_s32(0x800385A0u) * 12u + 8 /*RegisteredSamples.count*/, count);
                        for (i = 0; i < count; ++i)
                            {
                                pp_st_u16(entry + 2 /*SampleRecord.references*/, 0);
                                ({ u32 _o = entry; entry += 28u; entry; });
                            }
                        pp_st_s32(0x800385A0u, pp_ld_s32(0x800385A0u) + 1);
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        return 1;
                    }
                return 0;
            }
        return 1;
    }
}

PPRet pp_thunk_dataInsertSDir(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertSDir(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertSDir = { "dataInsertSDir", 0x8001605Cu, "ii", 'i', 32, pp_thunk_dataInsertSDir, 'g' };
