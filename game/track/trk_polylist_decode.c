/*
 * trk_polylist_decode — expands a run-length polygon index list.
 *
 * Reads big-endian 16-bit words, each holding a run length in the top 3 bits
 * (count - 1) and a first value in the low 13 bits, until count entries are
 * produced. Every value of a run equal to marker is written from the front of
 * the output, every other value from the back.
 *
 * ROM: 0x800ADCE0 (120 bytes)
 */
#include "pp_rt.h"

void pp_trk_polylist_decode(u32 input, s32 count, u32 front, u32 marker);

/* trk_polylist_decode @ 0x800ADCE0 */
void pp_trk_polylist_decode(u32 input, s32 count, u32 front, u32 marker)
{
    {
        u32 back = front + (u32)count * 2u - 1 * 2u;
        u32 value;
        s32 run;
        while (count > 0)
            {
                value = ((u32)pp_ld_u8(input + 0 * 1u) << 8) + pp_ld_u8(input + 1 * 1u);
                input += 2 * 1u;
                run = (s32)(value >> 13);
                value = value & 8191;
                count = count - run - 1;
                do
                    {
                        run--;
                        if (value == marker)
                            {
                                pp_st_u16(({ u32 _o = front; front += 2u; _o; }), (u16)value++);
                            }
                        else
                            {
                                pp_st_u16(({ u32 _o = back; back -= 2u; _o; }), (u16)value++);
                            }
                    }
                while (run >= 0);
            }
    }
}

PPRet pp_thunk_trk_polylist_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_trk_polylist_decode(a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_trk_polylist_decode = { "trk_polylist_decode", 0x800ADCE0u, "iiii", 'v', 32, pp_thunk_trk_polylist_decode, 'g' };
