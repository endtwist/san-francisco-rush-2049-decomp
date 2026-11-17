/*
 * lang_init — first-time setup of the language texts.
 *
 * Once only (flag 0x80118EE4): sets the wanted language to 0, loads the language resource whose number is the byte at 0x8002E860, activates it, parses it
 * with lang_text_parse and runs lang_update.
 *
 * ROM: 0x800A5158 (128 bytes)
 */
#include "pp_rt.h"

void pp_lang_init(void);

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
