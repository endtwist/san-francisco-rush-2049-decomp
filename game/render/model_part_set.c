/*
 * model_part_set — sets a model part's value and marks it changed.
 *
 * `id` selects an 88-byte model record (id >> 10 picks the list in 0x801161F4,
 * id & 1023 the record). With part >= 0 and inside the record's part count (s16
 * at +22) the 16-byte part entry gets `value` and flag 0x8000 and 1 is returned;
 * past the count it returns 0. With part < 0 every part gets `value`, but the
 * flag is set on the entry at the negative index each time (the original does
 * this), and 1 is returned.
 *
 * ROM: 0x8008B000 (216 bytes)
 */
#include "pp_rt.h"

s32 pp_model_part_set(u16 id, s16 part, u16 value);

s32 pp_model_part_set(u16 id, s16 part, u16 value)
{
    {
        u32 m;
        s32 i;
        m = pp_ld_u32(0x801161F4u + (u32)(id >> 10) * 8u + 0 /*.models*/) + (u32)(id & 1023) * 88u;
        if (part >= 0)
            {
                if (part >= pp_ld_s16(m + 22 /*.count*/))
                    {
                        return 0;
                    }
                pp_st_u16(m + 24 /*.part*/ + (u32)part * 16u + 0 /*.value*/, value);
                pp_st_u16(m + 24 /*.part*/ + (u32)part * 16u + 2 /*.flags*/, (u16)(pp_ld_u16(m + 24 /*.part*/ + (u32)part * 16u + 2 /*.flags*/) | 32768));
            }
        else
            {
                for (i = 0; i < pp_ld_s16(m + 22 /*.count*/); i++)
                    {
                        pp_st_u16(m + 24 /*.part*/ + (u32)i * 16u + 0 /*.value*/, value);
                        pp_st_u16(m + 24 /*.part*/ + (u32)part * 16u + 2 /*.flags*/, (u16)(pp_ld_u16(m + 24 /*.part*/ + (u32)part * 16u + 2 /*.flags*/) | 32768));
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_model_part_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_model_part_set((u16)a[0].v.i, (s16)a[1].v.i, (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_model_part_set = { "model_part_set", 0x8008B000u, "iii", 'i', 32, pp_thunk_model_part_set, 'g' };
