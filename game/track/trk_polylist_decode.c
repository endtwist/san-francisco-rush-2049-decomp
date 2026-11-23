/*
 * trk_polylist_decode — expands a run-length polygon index list.
 *
 * Reads big-endian 16-bit words, each holding a run length in the top 3 bits
 * (count - 1) and a first value in the low 13 bits, until count entries are
 * produced. Every value of a run equal to marker is written from the front of
 * the output, every other value from the back.
 *
 * The stream and the output are typed parameters (the registry thunk gathers them from the loaded collision data).
 *
 * ROM: 0x800ADCE0 (120 bytes)
 */
#include "native/types.h"

void trk_polylist_decode(const u8 *input, s32 count, u16 *front, u32 marker);

void trk_polylist_decode(const u8 *input, s32 count, u16 *front, u32 marker)
{
    u16 *back = front + count - 1;

    while (count > 0) {
        u32 value = ((u32)input[0] << 8) + input[1];
        s32 run;

        input += 2;
        run = (s32)(value >> 13);
        value = value & 8191;
        count = count - run - 1;
        do {
            run--;
            if (value == marker)
                *front++ = (u16)value++;
            else
                *back-- = (u16)value++;
        } while (run >= 0);
    }
}

#define POLY_SLACK 16
#define POLY_MAX 65536
