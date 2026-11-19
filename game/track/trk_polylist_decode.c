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
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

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

PPRet pp_thunk_trk_polylist_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s32 count = (s32)a[1].v.i;
        u32 n;

        if (count > 0 && count <= POLY_MAX) {
            u8 *in = (u8 *)calloc((size_t)count * 2 + 16, 1);
            u16 *buf = (u16 *)calloc((size_t)count + 2 * POLY_SLACK, sizeof(u16));
            u32 base = a[2].v.i - 2u * POLY_SLACK;
            u8 *raw = (u8 *)calloc(((size_t)count + 2 * POLY_SLACK) * 2, 1);
            u32 k;

            nt_get(a[0].v.i, in, (u32)count * 2 + 16);
            nt_get(base, raw, ((u32)count + 2 * POLY_SLACK) * 2);
            for (k = 0; k < (u32)count + 2 * POLY_SLACK; k++)
                buf[k] = (u16)((raw[2 * k] << 8) | raw[2 * k + 1]);
            trk_polylist_decode(in, count, buf + POLY_SLACK, a[3].v.i);
            for (k = 0; k < (u32)count + 2 * POLY_SLACK; k++) {
                raw[2 * k] = (u8)(buf[k] >> 8);
                raw[2 * k + 1] = (u8)buf[k];
            }
            nt_put(base, raw, ((u32)count + 2 * POLY_SLACK) * 2);
            free(in); free(buf); free(raw);
            (void)n;
        }
    }
    return r;
}
const PPPortInfo pp_info_trk_polylist_decode = { "trk_polylist_decode", 0x800ADCE0u, "iiii", 'v', 32, pp_thunk_trk_polylist_decode, 'g' };
