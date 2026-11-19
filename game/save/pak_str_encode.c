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
 * Native: both strings are `u8 *` into contiguous windows of the bytes at their N64 addresses (native/nat_buf.h; the thunk writes the changed bytes back); the 256-entry code table is pak.char_table (heap_types.spec).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_buf.h"

void pp_pak_str_encode(u8 *output, const u8 *input, u8 limit);

void pp_pak_str_encode(u8 *output, const u8 *input, u8 limit)
{
    s32 count = 0;
    s32 index;
    const u8 *cursor = input;
    u8 *destination = output;

    if (*input == 255) {
        cursor++;
        while (cursor[0] != 0 || cursor[1] != 0) {
            u32 code = (u32)((cursor[0] << 8) | cursor[1]);
            cursor += 2;
            for (index = 0; index < 256; index++) {
                if (code == pak.char_table[index]) {
                    *destination++ = (u8)index;
                    count++;
                    break;
                }
            }
            if (count == limit) {
                break;
            }
        }
    } else {
        while (*cursor != 0) {
            u32 code = *cursor;
            for (index = 0; index < 256; index++) {
                if (pak.char_table[index] == code) {
                    *destination++ = (u8)index;
                    count++;
                    break;
                }
            }
            if (count == limit) {
                break;
            }
            cursor++;
        }
    }
    while (count < limit) {
        *destination++ = 0;
        count++;
    }
}

PPRet pp_thunk_pak_str_encode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin2 w;
    u8 *output, *input;
    nat_win2_open(&w, a[0].v.i, NAT_WIN, a[1].v.i, NAT_WIN, &output, &input);
    pp_pak_str_encode(output, input, (u8)a[2].v.i);
    nat_win2_close(&w);
    return r;
}
const PPPortInfo pp_info_pak_str_encode = { "pak_str_encode", 0x800A150Cu, "iii", 'v', 32, pp_thunk_pak_str_encode, 'g' };
