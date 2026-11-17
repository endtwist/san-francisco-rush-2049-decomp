/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : lang_init
 *   ROM addr : 0x800A5158   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800A5158.c (byte-matched; lock src/blob/func_800A5158.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/lang_init.c (see docs/058). */
#include "pp_rt.h"

void pp_lang_init(void);

/* lang_init @ 0x800A5158: mechanically ported by port.py */
void pp_lang_init(void)
{
    {
        s8 initialized = 1;
        if (pp_ld_s8(0x80118EE4u) == 0)
            {
                pp_st_s8(0x80118EE4u, initialized);
                pp_st_s16(0x8013FEC8u, 0);
                pp_st_u8(0x80140A10u, pp_ld_u8(0x8002E860u));
                pp_st_s32(0x80140AF0u, (s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(s32)pp_ld_u8(0x8002E860u)), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0)));
                pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)pp_ld_s32(0x80140AF0u)));
                pp_call_v(0x800A4E58u, "", "lang_text_parse", 0);
                pp_call_v(0x800A510Cu, "", "lang_update", 0);
            }
    }
}

PPRet pp_thunk_lang_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_init();
    return r;
}
const PPPortInfo pp_info_lang_init = { "lang_init", 0x800A5158u, "", 'v', 32, pp_thunk_lang_init, 'g' };
