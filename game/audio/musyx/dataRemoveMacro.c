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
#include "state.h"
#include "rom_calls.h"

s32 pp_dataRemoveMacro(u16 id);

s32 pp_dataRemoveMacro(u16 id)
{
    {
        u32 range;
        u32 entry;
        s32 first;
        s32 i;
        s32 j;
        hwDisableIrq();
        range = 0x8003DA28u + (u32)(id >> 6) * 4u;
        if (pp_ld_u16(range + 0 /*ResourceRange.count*/) != 0)
            {
                first = pp_ld_u16(range + 2 /*ResourceRange.first*/);
                for (i = 0; i < pp_ld_u16(range + 0 /*ResourceRange.count*/) && LD(arr_8003E228, first + i, id) != id; ++i)
                    {
                    }
                if (i < pp_ld_u16(range + 0 /*ResourceRange.count*/))
                    {
                        entry = 0x8003E228u + (u32)(first + i) * 8u;
                        pp_st_u16(entry + 6 /*ResourceEntry.references*/, (u16)(pp_ld_u16(entry + 6 /*ResourceEntry.references*/) - 1));
                        if (pp_ld_u16(entry + 6 /*ResourceEntry.references*/) == 0)
                            {
                                for (j = first + i + 1; j < LD(data_registry.macro_count); ++j)
                                    {
                                        pp_copy(0x8003E228u + (u32)(j - 1) * 8u, 0x8003E228u + (u32)j * 8u, 8u);
                                    }
                                for (i = 0; i < 512; ++i)
                                    {
                                        if (first < LD(arr_8003DA28, i, first))
                                            {
                                                ST(arr_8003DA28, i, first, (u16)(LD(arr_8003DA28, i, first) - 1));
                                            }
                                    }
                                pp_st_u16(range + 0 /*ResourceRange.count*/, (u16)(pp_ld_u16(range + 0 /*ResourceRange.count*/) - 1));
                                ST(data_registry.macro_count, LD(data_registry.macro_count) - 1);
                            }
                    }
            }
        hwEnableIrq();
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
