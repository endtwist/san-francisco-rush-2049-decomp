/*
 * pak_str_encode — converts a string to Controller Pak font codes.
 *
 * Reads either 0xFF-prefixed big-endian halfword characters (ended by a
 * zero halfword) or single bytes (ended by 0). Each is looked up in the
 * 256-entry halfword table at 0x8011EAEC and the matching index written
 * to `output`; a character with no match is skipped. Stops after `limit`
 * codes and zero-pads the output up to `limit`.
 *
 * ROM: 0x800A150C (312 bytes)
 */
#include "pp_rt.h"

void pp_pak_str_encode(u32 output, u32 input, u8 limit);

void pp_pak_str_encode(u32 output, u32 input, u8 limit)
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

PPRet pp_thunk_pak_str_encode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_str_encode(a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_str_encode = { "pak_str_encode", 0x800A150Cu, "iii", 'v', 32, pp_thunk_pak_str_encode, 'g' };
