/*
 * lang_init — first-time setup of the language texts.
 *
 * Runs once: sets the wanted language to 0, loads the language resource that default_language names, activates it, parses it with lang_text_parse and runs
 * lang_update.
 *
 * ROM: 0x800A5158 (128 bytes)
 */
#include "native/nat_language.h"

s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, void *arena);
void pp_lang_text_parse(void);
void pp_lang_update(void);
void pp_res_slot_activate(s32 index);

void pp_lang_init(void)
{
    if (lang_inited == 0) {
        lang_inited = 1;
        nat_language_set(0);
        loaded_language = default_language;
        lang_res_slot = bsp_resource_request((u32)default_language, 0, 0, 0, NULL);
        pp_res_slot_activate(lang_res_slot);
        pp_lang_text_parse();
        pp_lang_update();
    }
}
