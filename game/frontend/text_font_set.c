/*
 * text_font_set — selects the current font and makes sure its resources are loaded.
 *
 * Stores the font number in 0x80149DA0 and returns the previous one. For a number other than -1 it finds the font's two resources (slots 38 + font and
 * 22 + font), requesting and activating them when absent.
 *
 * ROM: 0x800B4200 (232 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

s32 pp_text_font_set(s32 selection);

s32 pp_text_font_set(s32 selection)
{
    {
        s8 old;
        old = pp_ld_s8(0x80149DA0u);
        pp_st_s8(0x80149DA0u, (s8)selection);
        if (selection != -1)
            {
                if (pp_st_s32(0x80149780u, res_slot_find(pp_ld_s8(0x80149DA0u) + 38, -1)) < 0)
                    {
                        res_slot_activate(pp_st_s32(0x80149780u, res_request(pp_ld_s8(0x80149DA0u) + 38, 0, 0, 1, 0)));
                    }
                if (pp_st_s32(0x801497A4u, res_slot_find(pp_ld_s8(0x80149DA0u) + 22, -1)) < 0)
                    {
                        res_slot_activate(pp_st_s32(0x801497A4u, res_request(pp_ld_s8(0x80149DA0u) + 22, 0, 0, 0, pp_ld_u32(0x80114740u))));
                    }
                text_font_tables_refresh(old != selection);
            }
        if (selection == 0)
            {
                text_spacing_set(1);
            }
        return old;
    }
}

PPRet pp_thunk_text_font_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_text_font_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_font_set = { "text_font_set", 0x800B4200u, "i", 'i', 32, pp_thunk_text_font_set, 'g' };
