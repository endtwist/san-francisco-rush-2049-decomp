/*
 * dataRemoveMacro — MusyX: drops a reference on a SoundMacro.
 *
 * Under the engine lock, finds the macro in its 64-id range and decrements
 * its reference count. At 0 the entry is removed from the macro table
 * (0x8003E228), every later range's `first` moves down by one, and the range
 * and table counts shrink. Always returns 0, whether or not anything was
 * removed.
 *
 * ROM: 0x80016998 (608 bytes)
 */
#include "pp_rt.h"

s32 pp_dataRemoveMacro(u16 id);

s32 pp_dataRemoveMacro(u16 id)
{
    {
        u32 range;
        u32 entry;
        s32 first;
        s32 i;
        s32 j;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        range = 0x8003DA28u + (u32)(id >> 6) * 4u;
        if (pp_ld_u16(range + 0 /*ResourceRange.count*/) != 0)
            {
                first = pp_ld_u16(range + 2 /*ResourceRange.first*/);
                for (i = 0; i < pp_ld_u16(range + 0 /*ResourceRange.count*/) && pp_ld_u16(0x8003E228u + (u32)(first + i) * 8u + 4 /*ResourceEntry.id*/) != id; ++i)
                    {
                    }
                if (i < pp_ld_u16(range + 0 /*ResourceRange.count*/))
                    {
                        entry = 0x8003E228u + (u32)(first + i) * 8u;
                        pp_st_u16(entry + 6 /*ResourceEntry.references*/, (u16)(pp_ld_u16(entry + 6 /*ResourceEntry.references*/) - 1));
                        if (pp_ld_u16(entry + 6 /*ResourceEntry.references*/) == 0)
                            {
                                for (j = first + i + 1; j < pp_ld_s32(0x8003DA20u); ++j)
                                    {
                                        pp_copy(0x8003E228u + (u32)(j - 1) * 8u, 0x8003E228u + (u32)j * 8u, 8u);
                                    }
                                for (i = 0; i < 512; ++i)
                                    {
                                        if (first < pp_ld_u16(0x8003DA28u + (u32)i * 4u + 2 /*ResourceRange.first*/))
                                            {
                                                pp_st_u16(0x8003DA28u + (u32)i * 4u + 2 /*ResourceRange.first*/, (u16)(pp_ld_u16(0x8003DA28u + (u32)i * 4u + 2 /*ResourceRange.first*/) - 1));
                                            }
                                    }
                                pp_st_u16(range + 0 /*ResourceRange.count*/, (u16)(pp_ld_u16(range + 0 /*ResourceRange.count*/) - 1));
                                pp_st_s32(0x8003DA20u, pp_ld_s32(0x8003DA20u) - 1);
                            }
                    }
            }
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
        return 0;
    }
}

PPRet pp_thunk_dataRemoveMacro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveMacro((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveMacro = { "dataRemoveMacro", 0x80016998u, "i", 'i', 32, pp_thunk_dataRemoveMacro, 'g' };
