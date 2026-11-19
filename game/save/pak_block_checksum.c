/*
 * pak_block_checksum — checksum of a Controller Pak save block.
 *
 * Folds `size` bytes starting at `data` into an accumulator, choosing the
 * operation from each byte's low three bits: 0 subtract, 1 or, 2 and,
 * 3 xor, 4 multiply, 5 divide, 6 and 7 add. Returns the accumulator.
 *
 * ROM: 0x800B466C (180 bytes)
 * Native: the block is a `const u8 *` into a contiguous window of `size` bytes at its N64 address (native/nat_buf.h, built by the thunk). The divisor of case 5 is the byte itself, whose low three bits are 5, so it is never 0.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_buf.h"

u32 pp_pak_block_checksum(const u8 *data, u32 size);

u32 pp_pak_block_checksum(const u8 *data, u32 size)
{
    const u8 *cursor = data;
    u32 result = 0;
    u32 value;

    while (size != 0) {
        value = *cursor;
        switch (value & 7) {
        case 0:
            result = result - value;
            break;
        case 1:
            result = result | value;
            break;
        case 2:
            result = result & value;
            break;
        case 3:
            result = result ^ value;
            break;
        case 4:
            result = result * value;
            break;
        case 5:
            result = result / value;
            break;
        default:
            result = result + value;
            break;
        }
        cursor++;
        size--;
    }
    return result;
}

PPRet pp_thunk_pak_block_checksum(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    u32 size = a[1].v.i;
    const u8 *data = nat_win_open(&w, a[0].v.i, size > 0x10000u ? 0x10000u : size);
    r.i = pp_pak_block_checksum(data, size);
    nat_win_close(&w);
    return r;
}
const PPPortInfo pp_info_pak_block_checksum = { "pak_block_checksum", 0x800B466Cu, "ii", 'i', 32, pp_thunk_pak_block_checksum, 'g' };
