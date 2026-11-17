/*
 * dataAddSampleReference — MusyX: takes a reference on a sample and loads it
 * on first use.
 *
 * Finds the registered sample directory (table at 0x800385A8) whose record
 * array is `records`, then walks that array (28-byte records, ended by id
 * 0xFFFF) for `id`. On the sample's first reference its data address is set
 * to the directory's base plus the record offset and hwSaveSample() is
 * called to hand it to the hardware layer. The reference count is then
 * incremented. Always returns 1.
 *
 * ROM: 0x800162AC (252 bytes)
 */
#include "pp_rt.h"

s32 pp_dataAddSampleReference(u16 id, u32 records);

s32 pp_dataAddSampleReference(u16 id, u32 records)
{
    PP_FRAME(_fp, 8);
    {
        u32 index;
        for (index = 0; index < (u32)pp_ld_s32(0x800385A0u) && pp_ld_u32(0x800385A8u + index * 12u + 0 /*RegisteredSamples.records*/) != records; ++index)
            {
            }
        while (pp_ld_u16(records + 0 /*SampleRecord.identifier*/) != 65535)
            {
                if (pp_ld_u16(records + 0 /*SampleRecord.identifier*/) == id)
                    {
                        if (pp_ld_u16(records + 2 /*SampleRecord.references*/) == 0)
                            {
                                pp_st_u32(records + 8 /*SampleRecord.data*/, pp_ld_u32(0x800385A8u + index * 12u + 4 /*RegisteredSamples.base*/) + pp_ld_u32(records + 4 /*SampleRecord.offset*/) * 1u);
                                pp_st_u32(_fp + 0, records + 12 /*SampleRecord.descriptor*/);
                                pp_call_v(0x80014CFCu, "ii", "hwSaveSample", 2, pp_ai(_fp + 0), pp_ai(records + 8 /*SampleRecord.data*/));
                            }
                        pp_st_u16(records + 2 /*SampleRecord.references*/, (u16)(pp_ld_u16(records + 2 /*SampleRecord.references*/) + 1));
                        break;
                    }
                ({ u32 _o = records; records += 28u; records; });
            }
        return 1;
    }
}

PPRet pp_thunk_dataAddSampleReference(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataAddSampleReference((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataAddSampleReference = { "dataAddSampleReference", 0x800162ACu, "ii", 'i', 32, pp_thunk_dataAddSampleReference, 'g' };
