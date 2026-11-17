/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : RenameBlit
 *   ROM addr : 0x800EF5B0   size: 124 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EF5B0.c (byte-matched; lock src/blob/func_800EF5B0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/hud/RenameBlit.c (see docs/058). */
#include "pp_rt.h"

void pp_RenameBlit(u32 blit, u32 name, s32 preserve);

/* RenameBlit @ 0x800EF5B0: mechanically ported by port.py */
void pp_RenameBlit(u32 blit, u32 name, s32 preserve)
{
    {
        u32 ti;
        pp_st_u32(blit + 0 /*Blit.name*/, name);
        if (preserve)
            {
                if (!(ti = pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(blit + 0 /*Blit.name*/)), pp_ai(blit + 12 /*Blit.texIndex*/), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))))
                    {
                    }
                pp_st_u32(blit + 8 /*Blit.info*/, ti);
            }
        else
            {
                pp_call_v(0x800B362Cu, "i", "InitBlit", 1, pp_ai(blit));
            }
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blit));
    }
}

PPRet pp_thunk_RenameBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_RenameBlit(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_RenameBlit = { "RenameBlit", 0x800EF5B0u, "iii", 'v', 32, pp_thunk_RenameBlit, 'g' };
