/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B24EC
 *   ROM addr : 0x800B24EC   size: 364 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B24EC.c (byte-matched; lock src/blob/func_800B24EC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B24EC.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800B24EC(u32 name, u32 out, s8 lo, s8 hi, s32 err);

/* func_800B24EC @ 0x800B24EC: mechanically ported by port.py */
u32 pp_func_800B24EC(u32 name, u32 out, s8 lo, s8 hi, s32 err)
{
    PP_FRAME(_fp, 40);
    {
        s32 i;
        u32 found;
        (found = (u32)(((u32)(0))));
        pp_call_i(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)(name)));
        if ((((s32)(lo)) < 0))
            {
                (lo = (s8)(((s8)(0))));
            }
        if (((((s32)(hi)) < 0) || (((s32)(hi)) >= ((s32)(pp_ld_u8(0x80140BDCu))))))
            {
                (hi = (s8)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))));
            }
        for ((i = (s32)(((s32)(lo)))); (i <= ((s32)(hi))); (i++))
            {
                if ((!((s8)pp_call_i(0x80092D80u, "i", "func_80092D80", 1, pp_ai((u32)(i))))))
                    {
                        continue;
                    }
                (found = (u32)(((u32)(pp_call_i(0x80092C58u, "iiiii", "entity_name_copy", 5, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(pp_ld_u32(((0x80151AE8u + (u32)(i) * 8u) + 0 /*NameTable.base*/)))))), pp_ai((u32)(pp_ld_u32(((0x80151AE8u + (u32)(i) * 8u) + 4 /*NameTable.count*/)))), pp_ai((u32)(((u32)(36)))), pp_ai((u32)(0x8009508Cu)))))));
                if ((found != ((u32)(0))))
                    {
                        break;
                    }
            }
        if ((found == ((u32)(0))))
            {
                if ((err == 1))
                    {
                        ;
                    }
                else
                    if ((err == 2))
                        {
                            ;
                        }
                pp_st_s16(out, ((s16)(0)));
                return ((u32)(0));
            }
        pp_st_s16(out, ((s16)(((((s32)((u32)(found) - (u32)(pp_ld_u32(((0x80151AE8u + (u32)(i) * 8u) + 0 /*NameTable.base*/)))) / 36)) | ((i << 10))))));
        return found;
    }
}

PPRet pp_thunk_func_800B24EC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800B24EC((u32)a[0].v.i, (u32)a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B24EC = { "func_800B24EC", 0x800B24ECu, "iiiii", 'i', 32, pp_thunk_func_800B24EC, 'g' };
