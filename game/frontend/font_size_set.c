/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : object_create
 *   ROM addr : 0x800B42F0   size: 112 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/credits_scroll_grp/gr3_b.c : object_create (draft_c, whole)
 *   oracle   : PASS 31/31 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/frontend/). Do not edit: fix the override. */
#include "pp_rt.h"

static s32 pp_text_font_set(s32 selection);
s32 pp_font_size_set(s32 sel);

static /* slot_state_setup @ 0x800B4200: mechanically ported by port.py */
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
                pp_call_v(0x800B3D18u, "i", "sound_update_channel", 1, pp_ai((u32)(old != selection)));
            }
        if (selection == 0)
            {
                (s8)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai(1));
            }
        return old;
    }
}

/* object_create @ 0x800B42F0: mechanically ported by port.py */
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
