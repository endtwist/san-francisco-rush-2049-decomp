/*
 * lang_update — reloads the language texts when the selected language changed.
 *
 * When the wanted language (s16 0x8013FEC8) differs from the loaded one (0x80140A10) it swaps the language resource (lang_res_swap), records the new
 * language and re-parses the text with lang_text_parse.
 *
 * ROM: 0x800A510C (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_language.h"
#include "rom_calls.h"
void pp_lang_text_parse(void);
void pp_lang_res_swap(s32 arg0, s32 arg1);

void pp_lang_update(void);

void pp_lang_update(void)
{
    if (nat_language_get() != loaded_language) {
        pp_lang_res_swap((s32)loaded_language, (s32)nat_language_get());
        loaded_language = (u8)nat_language_get();
        pp_lang_text_parse();
    }
}

PPRet pp_thunk_lang_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_update();
    return r;
}
const PPPortInfo pp_info_lang_update = { "lang_update", 0x800A510Cu, "", 'v', 32, pp_thunk_lang_update, 'g' };
