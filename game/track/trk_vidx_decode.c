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
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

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

PPRet pp_thunk_trk_vidx_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s32 n = (s32)a[1].v.i;
        s32 m = n > 0 ? (n < VIDX_MAX ? n : VIDX_MAX) : 0;
        u32 ilen = (u32)m * 3 + 16, olen = ((u32)m + VIDX_SLACK) * 2, k;
        u8 *in = (u8 *)calloc(ilen, 1);
        u8 *raw = (u8 *)calloc(olen, 1);
        s16 *buf = (s16 *)calloc((size_t)m + VIDX_SLACK, sizeof(s16));

        nt_get(a[0].v.i, in, ilen);
        nt_get(a[2].v.i, raw, olen);
        for (k = 0; k < olen / 2; k++)
            buf[k] = (s16)((raw[2 * k] << 8) | raw[2 * k + 1]);
        r.i = (u32)trk_vidx_decode(in, n, buf);
        for (k = 0; k < olen / 2; k++) {
            raw[2 * k] = (u8)((u16)buf[k] >> 8);
            raw[2 * k + 1] = (u8)buf[k];
        }
        nt_put(a[2].v.i, raw, olen);
        free(in); free(raw); free(buf);
    }
    return r;
}
const PPPortInfo pp_info_trk_vidx_decode = { "trk_vidx_decode", 0x800AD5D0u, "iii", 'i', 32, pp_thunk_trk_vidx_decode, 'g' };
