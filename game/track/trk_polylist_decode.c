/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : trk_polylist_decode
 *   ROM addr : 0x800ADCE0   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/dot_run_decode/group.c (byte-matched; lock src/blob/groups/dot_run_decode/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/trk_polylist_decode.c (see docs/058). */
#include "pp_rt.h"

void pp_trk_polylist_decode(u32 input, s32 count, u32 front, u32 marker);

/* trk_polylist_decode @ 0x800ADCE0: mechanically ported by port.py */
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
