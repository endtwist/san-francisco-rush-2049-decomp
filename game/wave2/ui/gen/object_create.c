/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : object_create
 *   ROM addr : 0x800B42F0   size: 112 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/credits_scroll_grp/gr3_b.c : object_create (draft_c, whole)
 *   oracle   : PASS 31/31 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static s32 pp_slot_state_setup(s32 selection);
s32 pp_object_create(s32 sel);

static /* slot_state_setup @ 0x800B4200: mechanically ported by port.py */
s32 pp_slot_state_setup(s32 selection)
{
    {
        s8 old;
        (old = (s8)(pp_ld_s8(0x80149DA0u)));
        pp_st_s8(0x80149DA0u, ((s8)(selection)));
        if ((selection != (-1)))
            {
                if (((pp_st_s32(0x80149780u, ((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)((((s32)(pp_ld_s8(0x80149DA0u))) + 38))), pp_ai((u32)((-1))))))) < 0))
                    {
                        pp_call_v(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(pp_st_s32(0x80149780u, ((s32)pp_call_i(0x80097798u, "iiiii", "audio_frame_sync", 5, pp_ai((u32)((((s32)(pp_ld_s8(0x80149DA0u))) + 38))), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(1)), pp_ai((u32)(((u32)(0))))))))));
                    }
                if (((pp_st_s32(0x801497A4u, ((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)((((s32)(pp_ld_s8(0x80149DA0u))) + 22))), pp_ai((u32)((-1))))))) < 0))
                    {
                        pp_call_v(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(pp_st_s32(0x801497A4u, ((s32)pp_call_i(0x80097798u, "iiiii", "audio_frame_sync", 5, pp_ai((u32)((((s32)(pp_ld_s8(0x80149DA0u))) + 22))), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(pp_ld_u32(0x80114740u)))))))));
                    }
                pp_call_v(0x800B3D18u, "i", "sound_update_channel", 1, pp_ai((u32)((((s32)(old)) != selection))));
            }
        if ((selection == 0))
            {
                ((s8)pp_call_i(0x800B41C0u, "i", "object_byte9_set", 1, pp_ai((u32)(((s8)(1))))));
            }
        return ((s32)(old));
    }
}

/* object_create @ 0x800B42F0: mechanically ported by port.py */
s32 pp_object_create(s32 sel)
{
    {
        s32 old;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(((u32)(((u32)(0)))))), pp_ai((u32)(1))));
        (old = (s32)(pp_slot_state_setup(sel)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return old;
    }
}

PPRet pp_thunk_object_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_object_create((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_object_create = { "object_create", 0x800B42F0u, "i", 'i', 32, pp_thunk_object_create, 'g' };
