/*
 * lang_update — reloads the language texts when the selected language changed.
 *
 * When the wanted language (s16 0x8013FEC8) differs from the loaded one (0x80140A10) it swaps the language resource (lang_res_swap), records the new
 * language and re-parses the text with lang_text_parse.
 *
 * ROM: 0x800A510C (76 bytes)
 */
#include "pp_rt.h"

void pp_lang_update(void);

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
