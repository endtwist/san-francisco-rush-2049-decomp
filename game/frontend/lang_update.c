/*
 * lang_update — reloads the language texts when the selected language changed.
 *
 * When the wanted language differs from loaded_language it swaps the language resource (lang_res_swap), records the new language and re-parses the text with
 * lang_text_parse.
 *
 * ROM: 0x800A510C (76 bytes)
 */
#include "native/nat_language.h"

void pp_lang_text_parse(void);
void pp_lang_res_swap(s32 arg0, s32 arg1);

void pp_lang_update(void)
{
    if (nat_language_get() != loaded_language) {
        pp_lang_res_swap((s32)loaded_language, (s32)nat_language_get());
        loaded_language = (u8)nat_language_get();
        pp_lang_text_parse();
    }
}
