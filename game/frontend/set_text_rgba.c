/*
 * set_text_rgba — sets the current text colour.
 *
 * When any of the four bytes differs from the stored colour at 0x80149B48, stores the new colour and clears 0x8012E6D0.
 *
 * ROM: 0x800B7360 (132 bytes)
 */
#include "pp_rt.h"

void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);

void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d)
{
    {
        if (a != pp_ld_u8(0x80149B48u + 0 * 1u) || b != pp_ld_u8(0x80149B48u + 1 * 1u) || c != pp_ld_u8(0x80149B48u + 2 * 1u) || d != pp_ld_u8(0x80149B48u + 3 * 1u))
            {
                pp_st_u8(0x80149B48u + 0 * 1u, a);
                pp_st_u8(0x80149B48u + 1 * 1u, b);
                pp_st_u8(0x80149B48u + 2 * 1u, c);
                pp_st_u8(0x80149B48u + 3 * 1u, d);
                pp_st_s32(0x8012E6D0u, 0);
            }
    }
}

PPRet pp_thunk_set_text_rgba(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_set_text_rgba((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_set_text_rgba = { "set_text_rgba", 0x800B7360u, "iiii", 'v', 32, pp_thunk_set_text_rgba, 'g' };
