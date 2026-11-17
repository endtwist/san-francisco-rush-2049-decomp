/*
 * font_size_set — selects a font under the text lock.
 *
 * Takes the lock queue 0x801461D0, calls text_font_set with sel, releases the lock and returns the previous font.
 *
 * ROM: 0x800B42F0 (112 bytes)
 */
#include "pp_rt.h"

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
                if (pp_st_s32(0x80149780u, (s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 38)), pp_ai((u32)-1))) < 0)
                    {
                        pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)pp_st_s32(0x80149780u, (s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 38)), pp_ai(0), pp_ai(0), pp_ai(1), pp_ai(0)))));
                    }
                if (pp_st_s32(0x801497A4u, (s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 22)), pp_ai((u32)-1))) < 0)
                    {
                        pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)pp_st_s32(0x801497A4u, (s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 22)), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(pp_ld_u32(0x80114740u))))));
                    }
                pp_call_v(0x800B3D18u, "i", "text_font_tables_refresh", 1, pp_ai((u32)(old != selection)));
            }
        if (selection == 0)
            {
                (s8)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai(1));
            }
        return old;
    }
}

s32 pp_font_size_set(s32 sel)
{
    {
        s32 old;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        old = pp_text_font_set(sel);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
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
