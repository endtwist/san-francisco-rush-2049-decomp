/*
 * dataGetMacro — MusyX: looks up a SoundMacro by id.
 *
 * The id's top bits (id >> 6) select a {count, first} range in the 512-entry
 * range index at 0x8003DA28. If the range is non-empty its slice of the
 * sorted macro table (8-byte entries at 0x8003E228) is binary-searched.
 * Returns the macro data pointer, or 0 if the id is not registered.
 *
 * ROM: 0x80016C20 (192 bytes)
 */
#include "pp_rt.h"

u32 pp_dataGetMacro(u16 key);

u32 pp_dataGetMacro(u16 key)
{
    {
        s32 group;
        s32 first;
        s32 count;
        group = key >> 6;
        count = pp_ld_u16(0x8003DA28u + (u32)group * 4u + 0 /*LookupGroup.count*/);
        pp_st_s32(0x80042634u, group);
        if (count != 0)
            {
                first = pp_ld_u16(0x8003DA28u + (u32)group * 4u + 2 /*LookupGroup.first*/);
                pp_st_u16(0x8004263Cu, key);
                pp_st_s32(0x80042630u, first);
                pp_st_u32(0x80042640u, pp_call_i(0x8001E864u, "iiiii", "sndBSearch", 5, pp_ai(0x80042638u), pp_ai(0x8003E228u + (u32)first * 8u), pp_ai((u32)count), pp_ai(8), pp_ai(0x80016BF8u)));
                if (pp_ld_u32(0x80042640u) != 0)
                    {
                        return pp_ld_u32(pp_ld_u32(0x80042640u) + 0 /*LookupEntry.value*/);
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_dataGetMacro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_dataGetMacro((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetMacro = { "dataGetMacro", 0x80016C20u, "i", 'i', 32, pp_thunk_dataGetMacro, 'g' };
