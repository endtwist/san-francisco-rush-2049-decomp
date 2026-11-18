/*
 * lang_init — first-time setup of the language texts.
 *
 * Once only (flag 0x80118EE4): sets the wanted language to 0, loads the language resource whose number is the byte at 0x8002E860, activates it, parses it
 * with lang_text_parse and runs lang_update.
 *
 * ROM: 0x800A5158 (128 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_lang_init(void);

void pp_lang_init(void)
{
    {
        s8 initialized = 1;
        if (pp_ld_s8(0x80118EE4u) == 0)
            {
                pp_st_s8(0x80118EE4u, initialized);
                ST(g_language.current, 0);
                pp_st_u8(0x80140A10u, pp_ld_u8(0x8002E860u));
                pp_st_s32(0x80140AF0u, res_request((s32)pp_ld_u8(0x8002E860u), 0, 0, 0, 0));
                res_slot_activate(pp_ld_s32(0x80140AF0u));
                lang_text_parse();
                lang_update();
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
