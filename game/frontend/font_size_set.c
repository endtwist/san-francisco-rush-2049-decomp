/*
 * font_size_set — selects a font under the text lock.
 *
 * Takes the lock queue 0x801461D0, calls text_font_set with sel, releases the lock and returns the previous font.
 *
 * ROM: 0x800B42F0 (112 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static s32 pp_text_font_set(s32 selection);
s32 pp_font_size_set(s32 sel);

static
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

s32 pp_font_size_set(s32 sel)
{
    {
        s32 old;
        rom_osRecvMesg(0x801461D0u, 0, 1);
        old = pp_text_font_set(sel);
        rom_osSendMesg(0x801461D0u, 0, 0);
        return old;
    }
}

PPRet pp_thunk_font_size_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_font_size_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_font_size_set = { "font_size_set", 0x800B42F0u, "i", 'i', 32, pp_thunk_font_size_set, 'g' };
