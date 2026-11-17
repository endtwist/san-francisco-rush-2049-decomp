/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : name_table_find_or_add
 *   ROM addr : 0x800F1D04   size: 888 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F1D04.c (byte-matched; lock src/blob/func_800F1D04.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/name_table_find_or_add.c (see docs/058). */
#include "pp_rt.h"

s16 pp_name_table_find_or_add(u32 name);

/* name_table_find_or_add @ 0x800F1D04: mechanically ported by port.py */
s16 pp_name_table_find_or_add(u32 name)
{
    PP_FRAME(_fp, 40);
    {
        s16 i;
        s16 j;
        s16 k;
        s16 oldest;
        s16 best;
        s32 slot;
        u32 victim;
        for (i = 0; i < 20; i++)
            {
                pp_st_u16(0x80151A78u + (u32)i * 2u, (u16)(pp_ld_u16(0x80151A78u + (u32)i * 2u) + 1));
            }
        for (i = 0; i < 20; i++)
            {
                if ((s32)pp_call_i(0x8008AD04u, "ii", "strcmp", 2, pp_ai(0x80151968u + (u32)i * 13u), pp_ai(name)) == 0)
                    {
                        pp_st_u16(0x80151A78u + (u32)i * 2u, 0);
                        return i;
                    }
            }
        for (i = 0; i < 20; i++)
            {
                if (pp_ld_u8(0x80151968u + (u32)i * 13u + 0 * 1u) == 0)
                    {
                        pp_call_i(0x800A473Cu, "ii", "strcpy", 2, pp_ai(0x80151968u + (u32)i * 13u), pp_ai(name));
                        pp_st_u16(0x80151A78u + (u32)i * 2u, 0);
                        return i;
                    }
            }
        for (i = 0; i < 20; i++)
            {
                pp_st_s16(_fp + 0 + (u32)i * 2u, 0);
            }
        for (j = 0; j < 12; j++)
            {
                for (k = 0; k < 3; k++)
                    {
                        for (i = 0; i < 5; i++)
                            {
                                slot = pp_ld_s32(0x80151690u + (u32)j * 60u + (u32)k * 20u + (u32)i * 4u);
                                if (slot >= 0 && slot < 20)
                                    {
                                        pp_st_s16(_fp + 0 + (u32)slot * 2u, (s16)(pp_ld_s16(_fp + 0 + (u32)slot * 2u) + 1));
                                    }
                            }
                    }
            }
        for (i = 0; i < 20; i++)
            {
                if (pp_ld_s16(_fp + 0 + (u32)i * 2u) == 0)
                    {
                        pp_call_i(0x800A473Cu, "ii", "strcpy", 2, pp_ai(0x80151968u + (u32)i * 13u), pp_ai(name));
                        pp_st_u16(0x80151A78u + (u32)i * 2u, 0);
                        return i;
                    }
            }
        oldest = 0;
        for (i = 0; i < 20; i++)
            {
                if (oldest < pp_ld_u16(0x80151A78u + (u32)i * 2u))
                    {
                        oldest = (s16)pp_ld_u16(0x80151A78u + (u32)i * 2u);
                        best = i;
                    }
            }
        victim = (u32)best;
        for (j = 0; j < 12; j++)
            {
                for (k = 0; k < 3; k++)
                    {
                        for (i = 0; i < 5; i++)
                            {
                                if ((u32)pp_ld_s32(0x80151690u + (u32)j * 60u + (u32)k * 20u + (u32)i * 4u) == victim)
                                    {
                                        pp_st_s32(0x80151690u + (u32)j * 60u + (u32)k * 20u + (u32)i * 4u, -1);
                                    }
                            }
                    }
            }
        pp_call_i(0x800A473Cu, "ii", "strcpy", 2, pp_ai(0x80151968u + (u32)best * 13u), pp_ai(name));
        pp_st_u16(0x80151A78u + (u32)best * 2u, 0);
        return best;
    }
}

PPRet pp_thunk_name_table_find_or_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_name_table_find_or_add(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_name_table_find_or_add = { "name_table_find_or_add", 0x800F1D04u, "i", 'i', 16, pp_thunk_name_table_find_or_add, 'g' };
