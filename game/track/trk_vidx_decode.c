/*
 * trk_vidx_decode — expands a run-length vertex index list.
 *
 * Reads a big-endian 16-bit value; when at least two entries remain and the
 * next byte is 224 or more, its low 5 bits give a run length, and the value is
 * written as consecutive increasing s16 indices for the whole run. Repeats
 * until n entries are produced. Returns the 16-bit value that follows the stream.
 *
 * The stream and the output are typed parameters (the registry thunk gathers them from the loaded collision data).
 *
 * ROM: 0x800AD5D0 (128 bytes)
 */
#include "native/types.h"

s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out);

s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out)
{
    u32 val;
    s32 cnt;

    if (n > 0) {
        do {
            val = (u32)((input[0] << 8) + input[1]);
            input += 2;
            if (n >= 2 && input[0] >= 224) {
                cnt = input[0] & ~224;
                input += 1;
            } else {
                cnt = 0;
            }
            n = n - cnt - 1;
            do {
                *out++ = (s16)val;
                cnt = cnt - 1;
                val = val + 1;
            } while (cnt >= 0);
        } while (n > 0);
    }
    val = (u32)((input[0] << 8) + input[1]);
    return (s32)(val & 65535);
}

#define VIDX_SLACK 32
#define VIDX_MAX 65536
