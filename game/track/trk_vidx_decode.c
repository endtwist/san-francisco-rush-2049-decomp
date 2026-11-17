/*
 * trk_vidx_decode — expands a run-length vertex index list.
 *
 * Reads a big-endian 16-bit value; when at least two entries remain and the
 * next byte is 224 or more, its low 5 bits give a run length, and the value is
 * written as consecutive increasing s16 indices for the whole run. Repeats
 * until n entries are produced.
 *
 * ROM: 0x800AD5D0 (128 bytes)
 */
#include "pp_rt.h"

s32 pp_trk_vidx_decode(u32 arg0, s32 arg1, u32 arg2);

/* trk_vidx_decode @ 0x800AD5D0 */
s32 pp_trk_vidx_decode(u32 arg0, s32 arg1, u32 arg2)
{
    {
        u32 val;
        s32 cnt;
        s32 t;
        if (arg1 > 0)
            {
                do
                    {
                        val = (u32)((pp_ld_u8(arg0 + 0 * 1u) << 8) + pp_ld_u8(arg0 + 1 * 1u));
                        arg0 += 2 * 1u;
                        if (arg1 >= 2 && (t = pp_ld_u8(arg0), t >= 224))
                            {
                                cnt = t & ~224;
                                arg0 += 1 * 1u;
                            }
                        else
                            {
                                cnt = 0;
                            }
                        arg1 = arg1 - cnt - 1;
                        do
                            {
                                pp_st_s16(arg2, (s16)val);
                                cnt = cnt - 1;
                                val = val + 1;
                                arg2 += 1 * 2u;
                            }
                        while (cnt >= 0);
                    }
                while (arg1 > 0);
            }
        val = (u32)((pp_ld_u8(arg0 + 0 * 1u) << 8) + pp_ld_u8(arg0 + 1 * 1u));
        return (s32)(val & 65535);
    }
}

PPRet pp_thunk_trk_vidx_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_trk_vidx_decode(a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_trk_vidx_decode = { "trk_vidx_decode", 0x800AD5D0u, "iii", 'i', 32, pp_thunk_trk_vidx_decode, 'g' };
