/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : lang_update
 *   ROM addr : 0x800A510C   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800A510C.c (byte-matched; lock src/blob/func_800A510C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/lang_update.c (see docs/058). */
#include "pp_rt.h"

void pp_lang_update(void);

/* lang_update @ 0x800A510C: mechanically ported by port.py */
void pp_lang_update(void)
{
    {
        if (pp_ld_s16(0x8013FEC8u) != pp_ld_u8(0x80140A10u))
            {
                pp_call_v(0x800A501Cu, "ii", "lang_res_swap", 2, pp_ai((u32)(s32)pp_ld_u8(0x80140A10u)), pp_ai((u32)(s32)pp_ld_s16(0x8013FEC8u)));
                pp_st_u8(0x80140A10u, (u8)pp_ld_s16(0x8013FEC8u));
                pp_call_v(0x800A4E58u, "", "lang_text_parse", 0);
            }
    }
}

PPRet pp_thunk_lang_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_update();
    return r;
}
const PPPortInfo pp_info_lang_update = { "lang_update", 0x800A510Cu, "", 'v', 32, pp_thunk_lang_update, 'g' };
