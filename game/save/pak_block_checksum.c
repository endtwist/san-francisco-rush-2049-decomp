/*
 * pak_block_checksum — checksum of a Controller Pak save block.
 *
 * Folds `size` bytes starting at `data` into an accumulator, choosing the
 * operation from each byte's low three bits: 0 subtract, 1 or, 2 and,
 * 3 xor, 4 multiply, 5 divide, 6 and 7 add. Returns the accumulator.
 *
 * ROM: 0x800B466C (180 bytes)
 */
#include "pp_rt.h"

u32 pp_pak_block_checksum(u32 data, u32 size);

u32 pp_pak_block_checksum(u32 data, u32 size)
{
    {
        u32 cursor = data;
        u32 result = 0;
        u32 value;
        while (size != 0)
            {
                value = pp_ld_u8(cursor);
                switch (value & 7)
                    {
                        case ((u32)0):
                            result = result - value;
                        cursor++;
                        break;
                        case ((u32)1):
                            result = result | value;
                        cursor++;
                        break;
                        case ((u32)2):
                            result = result & value;
                        cursor++;
                        break;
                        case ((u32)3):
                            result = result ^ value;
                        cursor++;
                        break;
                        case ((u32)4):
                            result = result * value;
                        cursor++;
                        break;
                        case ((u32)5):
                            result = pp_div_u32(result, value);
                        cursor++;
                        break;
                        default:
                            result = result + value;
                        cursor++;
                        break;
                    }
                size--;
            }
        return result;
    }
}

PPRet pp_thunk_pak_block_checksum(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_pak_block_checksum(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_block_checksum = { "pak_block_checksum", 0x800B466Cu, "ii", 'i', 32, pp_thunk_pak_block_checksum, 'g' };
