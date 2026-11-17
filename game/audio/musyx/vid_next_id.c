/*
 * vid_next_id — MusyX synth: returns the next value of the voice id counter
 * (0x80050A4C), skipping 0xFFFFFFFF.
 *
 * ROM: 0x8001EAEC (36 bytes)
 */
#include "pp_rt.h"

u32 pp_vid_next_id(void);

u32 pp_vid_next_id(void)
{
    {
        u32 value;
        do
            {
                value = ({ u32 _t1 = 0x80050A4Cu; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 1; pp_st_u32(_t1, _n); _o; });
            }
        while (value == 4294967295u);
        return value;
    }
}

PPRet pp_thunk_vid_next_id(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_vid_next_id();
    return r;
}
const PPPortInfo pp_info_vid_next_id = { "vid_next_id", 0x8001EAECu, "", 'i', 32, pp_thunk_vid_next_id, 'g' };
