/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : MBOX_FindTexture_Err
 *   ROM addr : 0x800B24EC   size: 364 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B24EC.c (byte-matched; lock src/blob/func_800B24EC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/hud/MBOX_FindTexture_Err.c (see docs/058). */
#include "pp_rt.h"

u32 pp_MBOX_FindTexture_Err(u32 name, u32 out, s8 lo, s8 hi, s32 err);

/* MBOX_FindTexture_Err @ 0x800B24EC: mechanically ported by port.py */
u32 pp_MBOX_FindTexture_Err(u32 name, u32 out, s8 lo, s8 hi, s32 err)
{
    PP_FRAME(_fp, 40);
    {
        s32 i;
        u32 found;
        found = 0;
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
                if (!(s8)pp_call_i(0x80092D80u, "i", "res_slot_loaded_get", 1, pp_ai((u32)i)))
                    {
                        continue;
                    }
                found = pp_call_i(0x80092C58u, "iiiii", "bsearch", 5, pp_ai(_fp + 0), pp_ai(pp_ld_u32(0x80151AE8u + (u32)i * 8u + 0 /*NameTable.base*/)), pp_ai(pp_ld_u32(0x80151AE8u + (u32)i * 8u + 4 /*NameTable.count*/)), pp_ai(36), pp_ai(0x8009508Cu));
                if (found != 0)
                    {
                        break;
                    }
            }
        if (found == 0)
            {
                if (err == 1)
                    {
                        ;
                    }
                else
                    if (err == 2)
                        {
                            ;
                        }
                pp_st_s16(out, 0);
                return 0;
            }
        pp_st_s16(out, (s16)(((s32)(found - pp_ld_u32(0x80151AE8u + (u32)i * 8u + 0 /*NameTable.base*/)) / 36) | (i << 10)));
        return found;
    }
}

PPRet pp_thunk_MBOX_FindTexture_Err(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_MBOX_FindTexture_Err(a[0].v.i, a[1].v.i, (s8)a[2].v.i, (s8)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_MBOX_FindTexture_Err = { "MBOX_FindTexture_Err", 0x800B24ECu, "iiiii", 'i', 32, pp_thunk_MBOX_FindTexture_Err, 'g' };
