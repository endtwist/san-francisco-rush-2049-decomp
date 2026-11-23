/*
 * lang_init — first-time setup of the language texts.
 *
 * Once only (flag 0x80118EE4): sets the wanted language to 0, loads the language resource whose number is the byte at 0x8002E860, activates it, parses it
 * with lang_text_parse and runs lang_update.
 *
 * ROM: 0x800A5158 (128 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_language.h"
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, void *arena);
void pp_lang_text_parse(void);
void pp_lang_update(void);
void pp_res_slot_activate(s32 index);

void pp_lang_init(void);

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

PPRet pp_thunk_lang_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_lang_init();
    return r;
}
const PPPortInfo pp_info_lang_init = { "lang_init", 0x800A5158u, "", 'v', 32, pp_thunk_lang_init, 'g' };
