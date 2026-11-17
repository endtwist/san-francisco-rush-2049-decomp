/*
 * res_record_find_by_name — finds a record by name in the loaded resource banks.
 *
 * Copies the name (16 characters at most; a missing name becomes the string at 0x80120E68), clamps the bank range first..last to the bank count
 * (byte 0x80140BDC), and for each loaded bank binary-searches its table of 88-byte records (0x801161F4). Returns (record index | bank << 10), or -1
 * when not found (complain only selects an error report that does nothing here).
 *
 * ROM: 0x80092E2C (436 bytes)
 */
#include "pp_rt.h"

static inline u32 pp_strcpy_(u32 d, u32 s)
{
    u32 r = d; u8 c;
    do { c = pp_ld_u8(s++); pp_st_u8(d++, c); } while (c);
    return r;
}

s32 pp_res_record_find_by_name(u32 name, s8 first, s8 last, s8 complain);

/* NOTE: string "AAANULLOBJ" located in dump at 0x80120E68 */

s32 pp_res_record_find_by_name(u32 name, s8 first, s8 last, s8 complain)
{
    PP_FRAME(_fp, 88);
    {
        s32 i;
        u32 found;
        found = 0;
        if (name == 0 || pp_ld_u8(name) == 0)
            {
                pp_strcpy_(_fp + 0 + 0 /*Rec.name*/, 0x80120E68u);
            }
        else
            {
                pp_call_i(0x80092DCCu, "iii", "strncpy", 3, pp_ai(_fp + 0 + 0 /*Rec.name*/), pp_ai(name), pp_ai(16));
            }
        if (first < 0)
            {
                first = 0;
            }
        if (last < 0 || last >= pp_ld_u8(0x80140BDCu))
            {
                last = (s8)(pp_ld_u8(0x80140BDCu) - 1);
            }
        for (i = first; i <= last; i++)
            {
                if ((s8)pp_call_i(0x80092D80u, "i", "res_slot_loaded_get", 1, pp_ai((u32)i)) == 0)
                    {
                        continue;
                    }
                found = pp_call_i(0x80092C58u, "iiiii", "bsearch", 5, pp_ai(_fp + 0), pp_ai(pp_ld_u32(0x801161F4u + (u32)i * 8u + 0 /*RecTable.base*/)), pp_ai(pp_ld_u32(0x801161F4u + (u32)i * 8u + 4 /*RecTable.count*/)), pp_ai(88u), pp_ai(0x80095120u));
                if (found != 0)
                    {
                        break;
                    }
            }
        if (found == 0)
            {
                if (complain)
                    ;
                return -1;
            }
        return ((s32)(found - pp_ld_u32(0x801161F4u + (u32)i * 8u + 0 /*RecTable.base*/)) / 88) | (i << 10);
    }
}

PPRet pp_thunk_res_record_find_by_name(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_res_record_find_by_name(a[0].v.i, (s8)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_res_record_find_by_name = { "res_record_find_by_name", 0x80092E2Cu, "iiii", 'i', 32, pp_thunk_res_record_find_by_name, 'g' };
