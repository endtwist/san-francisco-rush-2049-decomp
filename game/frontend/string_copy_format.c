/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : string_copy_format
 *   ROM addr : 0x80092E2C   size: 436 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/string_copy_format.c (byte-matched; lock src/blob/string_copy_format.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/string_copy_format.c (see docs/058). */
#include "pp_rt.h"

static inline u32 pp_strcpy_(u32 d, u32 s)
{
    u32 r = d; u8 c;
    do { c = pp_ld_u8(s++); pp_st_u8(d++, c); } while (c);
    return r;
}

s32 pp_string_copy_format(u32 name, s8 first, s8 last, s8 complain);

/* NOTE: string "AAANULLOBJ" located in dump at 0x80120E68 */

/* string_copy_format @ 0x80092E2C: mechanically ported by port.py */
s32 pp_string_copy_format(u32 name, s8 first, s8 last, s8 complain)
{
    PP_FRAME(_fp, 88);
    {
        s32 i;
        u32 found;
        (found = (u32)(((u32)(0))));
        if (((name == ((u32)(0))) || (((s32)(pp_ld_u8(name))) == 0)))
            {
                pp_strcpy_(((_fp + 0) + 0 /*Rec.name*/), ((u32)(0x80120E68u)));
            }
        else
            {
                pp_call_i(0x80092DCCu, "iii", "func_80092DCC", 3, pp_ai((u32)(((_fp + 0) + 0 /*Rec.name*/))), pp_ai((u32)(name)), pp_ai((u32)(16)));
            }
        if ((((s32)(first)) < 0))
            {
                (first = (s8)(((s8)(0))));
            }
        if (((((s32)(last)) < 0) || (((s32)(last)) >= ((s32)(pp_ld_u8(0x80140BDCu))))))
            {
                (last = (s8)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))));
            }
        for ((i = (s32)(((s32)(first)))); (i <= ((s32)(last))); (i++))
            {
                if ((((s32)(((s8)pp_call_i(0x80092D80u, "i", "func_80092D80", 1, pp_ai((u32)(i)))))) == 0))
                    {
                        continue;
                    }
                (found = (u32)(((u32)(pp_call_i(0x80092C58u, "iiiii", "entity_name_copy", 5, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(pp_ld_u32(((0x801161F4u + (u32)(i) * 8u) + 0 /*RecTable.base*/)))))), pp_ai((u32)(pp_ld_u32(((0x801161F4u + (u32)(i) * 8u) + 4 /*RecTable.count*/)))), pp_ai((u32)(88u)), pp_ai((u32)(0x80095120u)))))));
                if ((found != ((u32)(0))))
                    {
                        break;
                    }
            }
        if ((found == ((u32)(0))))
            {
                if (complain)
                    ;
                return (-1);
            }
        return ((((s32)((u32)(found) - (u32)(pp_ld_u32(((0x801161F4u + (u32)(i) * 8u) + 0 /*RecTable.base*/)))) / 88)) | ((i << 10)));
    }
}

PPRet pp_thunk_string_copy_format(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_string_copy_format((u32)a[0].v.i, (s8)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_string_copy_format = { "string_copy_format", 0x80092E2Cu, "iiii", 'i', 32, pp_thunk_string_copy_format, 'g' };
