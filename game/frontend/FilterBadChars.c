/*
 * FilterBadChars — checks an entered name against the list of disallowed words.
 *
 * Copies the 88-byte table of word pointers at 0x801149B4 to the stack and runs checkword on each entry until a null entry; returns the OR of the results
 * (nonzero when any word matched).
 *
 * ROM: 0x800F084C (200 bytes)
 */
#include "pp_rt.h"

u8 pp_FilterBadChars(s32 arg);

u8 pp_FilterBadChars(s32 arg)
{
    PP_FRAME(_fp, 88);
    {
        u8 r;
        u32 p;
        pp_copy(_fp + 0, 0x801149B4u, 88u);
        r = 0;
        p = _fp + 0 + 0 /*.p*/;
        for (; pp_ld_u8(pp_ld_u32(p)) != 0; ({ u32 _o = p; p += 4u; _o; }))
            {
                r = (u8)(r | (u8)pp_call_i(0x800F0674u, "ii", "checkword", 2, pp_ai(pp_ld_u32(p)), pp_ai((u32)arg)));
            }
        return r;
    }
}

PPRet pp_thunk_FilterBadChars(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_FilterBadChars((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_FilterBadChars = { "FilterBadChars", 0x800F084Cu, "i", 'i', 8, pp_thunk_FilterBadChars, 'g' };
