/*
 * dataRemoveSampleReference — MusyX: drops a reference on a sample.
 *
 * Looks for `id` in every registered sample directory and decrements its
 * reference count; at 0 it calls hwRemoveSample() with the sample's
 * descriptor and offset. If no sample in that directory is referenced any
 * more, the directory itself is removed with dataRemoveSDir(). Returns 1 if
 * the id was found, 0 otherwise.
 *
 * ROM: 0x800163A8 (296 bytes)
 */
#include "pp_rt.h"

s32 pp_dataRemoveSampleReference(u16 id);

s32 pp_dataRemoveSampleReference(u16 id)
{
    {
        u32 resource;
        s32 used;
        s32 found;
        u32 i;
        found = 0;
        for (i = 0; i < (u32)pp_ld_s32(0x800385A0u); i++)
            {
                used = 0;
                for (resource = pp_ld_u32(0x800385A8u + i * 12u + 0 /*RegisteredSamples.records*/); pp_ld_u16(resource + 0 /*SampleRecord.identifier*/) != 65535; ({ u32 _o = resource; resource += 28u; _o; }))
                    {
                        if (pp_ld_u16(resource + 0 /*SampleRecord.identifier*/) == id)
                            {
                                found = 1;
                                if (({ u32 _t1 = resource + 2 /*SampleRecord.references*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o - 1); pp_st_u16(_t1, _n); _n; }) == 0)
                                    {
                                        pp_call_v(0x80014D08u, "ii", "hwRemoveSample", 2, pp_ai(resource + 12 /*SampleRecord.descriptor*/), pp_ai(pp_ld_u32(resource + 4 /*SampleRecord.offset*/)));
                                    }
                            }
                        if (pp_ld_u16(resource + 2 /*SampleRecord.references*/) != 0)
                            {
                                used = 1;
                            }
                    }
                if (found)
                    {
                        if (!used)
                            {
                                (s32)pp_call_i(0x800161A0u, "i", "dataRemoveSDir", 1, pp_ai(pp_ld_u32(0x800385A8u + i * 12u + 0 /*RegisteredSamples.records*/)));
                            }
                        return 1;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_dataRemoveSampleReference(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveSampleReference((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveSampleReference = { "dataRemoveSampleReference", 0x800163A8u, "i", 'i', 32, pp_thunk_dataRemoveSampleReference, 'g' };
