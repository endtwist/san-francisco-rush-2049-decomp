/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A150C
 *   ROM addr : 0x800A150C   size: 312 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800A150C.c (byte-matched; lock src/blob/func_800A150C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/func_800A150C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A150C(u32 output, u32 input, u8 limit);

/* func_800A150C @ 0x800A150C: mechanically ported by port.py */
void pp_func_800A150C(u32 output, u32 input, u8 limit)
{
    {
        s32 count = 0;
        s32 index;
        u32 cursor = input;
        u32 destination = output;
        if (pp_ld_u8(input) == 255)
            {
                cursor++;
                while (pp_ld_u8(cursor + 0 * 1u) != 0 || pp_ld_u8(cursor + 1 * 1u) != 0)
                    {
                        u32 code = (u32)((pp_ld_u8(cursor + 0 * 1u) << 8) | pp_ld_u8(cursor + 1 * 1u));
                        cursor += 2 * 1u;
                        for (index = 0; index < 256; index++)
                            {
                                if (code == pp_ld_u16(0x8011EAECu + (u32)index * 2u))
                                    {
                                        pp_st_u8(destination++, (u8)index);
                                        count++;
                                        break;
                                    }
                            }
                        if (count == limit)
                            break;
                    }
            }
        else
            {
                while (pp_ld_u8(cursor) != 0)
                    {
                        u32 code;
                        for (index = 0, code = pp_ld_u8(cursor); index < 256; index++)
                            {
                                if (pp_ld_u16(0x8011EAECu + (u32)index * 2u) - code == 0)
                                    {
                                        pp_st_u8(destination++, (u8)index);
                                        count++;
                                        break;
                                    }
                            }
                        if (count == limit)
                            break;
                        cursor++;
                    }
            }
        while (count < limit)
            {
                pp_st_u8(destination++, 0);
                count++;
            }
    }
}

PPRet pp_thunk_func_800A150C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A150C(a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A150C = { "func_800A150C", 0x800A150Cu, "iii", 'v', 32, pp_thunk_func_800A150C, 'g' };
