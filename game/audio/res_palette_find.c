/*
 * res_palette_find — finds a named resource in the loaded resource banks (the
 * name does not match).
 *
 * Despite the name nothing is loaded. It copies `name` to a local buffer,
 * clamps the bank range to lo..hi (hi defaults to the last bank, count at
 * 0x80140BDC) and, for each bank that is loaded, binary-searches its sorted
 * 24-byte entries (base and count at 0x80138670 + bank * 8) for the name.
 * Returns the entry address and stores the id (entry index | bank << 10) in
 * the u16 at `out`; if there is no match returns 0 and stores 0. Callers use
 * the entry's data pointer (+20).
 *
 * ROM: 0x800B0F68 (364 bytes)
 */
#include "pp_rt.h"

u32 pp_res_palette_find(u32 name, u32 out, s8 lo, s8 hi);

u32 pp_res_palette_find(u32 name, u32 out, s8 lo, s8 hi)
{
    PP_FRAME(_fp, 32);
    {
        s32 i;
        u32 found = 0;
        pp_call_i(0x800A473Cu, "ii", "strcpy", 2, pp_ai(_fp + 0), pp_ai(name));
        if (lo < 0)
            {
                lo = 0;
            }
        if (hi < 0 || hi >= pp_ld_u8(0x80140BDCu))
            {
                hi = (s8)(pp_ld_u8(0x80140BDCu) - 1);
            }
        for (i = lo; i <= hi; i++)
            {
                if ((s8)pp_call_i(0x80092D80u, "i", "res_slot_loaded_get", 1, pp_ai((u32)i)) == 0)
                    {
                        continue;
                    }
                found = pp_call_i(0x80092C58u, "iiiii", "bsearch", 5, pp_ai(_fp + 0), pp_ai(pp_ld_u32(0x80138670u + (u32)i * 8u + 0 /*.base*/)), pp_ai(pp_ld_u32(0x80138670u + (u32)i * 8u + 4 /*.count*/)), pp_ai(24), pp_ai(0x8009508Cu));
                if (found != 0)
                    {
                        break;
                    }
            }
        if (found == 0)
            {
                pp_st_u16(out, 0);
                return 0;
            }
        pp_st_u16(out, (u16)(pp_div_s32((s32)(found - pp_ld_u32(0x80138670u + (u32)i * 8u + 0 /*.base*/)) / 1, 24) | (i << 10)));
        return found;
    }
}

PPRet pp_thunk_res_palette_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_res_palette_find(a[0].v.i, a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_res_palette_find = { "res_palette_find", 0x800B0F68u, "iiii", 'i', 32, pp_thunk_res_palette_find, 'g' };
