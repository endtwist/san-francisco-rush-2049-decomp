/*
 * lang_update — reloads the language texts when the selected language changed.
 *
 * When the wanted language (s16 0x8013FEC8) differs from the loaded one (0x80140A10) it swaps the language resource (lang_res_swap), records the new
 * language and re-parses the text with lang_text_parse.
 *
 * ROM: 0x800A510C (76 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_lang_update(void);

void pp_lang_update(void)
{
    {
        if (LD(g_language.current) != pp_ld_u8(0x80140A10u))
            {
                lang_res_swap((s32)pp_ld_u8(0x80140A10u), (s32)pp_ld_s16(0x8013FEC8u));
                pp_st_u8(0x80140A10u, (u8)LD(g_language.current));
                lang_text_parse();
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
