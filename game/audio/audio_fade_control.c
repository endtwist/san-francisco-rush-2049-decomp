/*
 * audio_fade_control — files a voice request node (kind 2 retires the entry).
 *
 * A node of kind 2 whose entry has flag byte 1 clear first moves every active
 * node for the same entry from the active list 0x80146160 to the free list
 * 0x80146138, clears the entry's flag byte 0 and handle, and puts itself on the
 * front of the free list. Any other node, and any kind-4 node, is put on the
 * front of the active list. The ROM takes the node in register s4 instead of
 * a0; list_remove and list_insert_before do the list work.
 *
 * ROM: 0x800953CC (212 bytes)
 */
#include "pp_rt.h"

void pp_audio_fade_control(u32 s4)
{
    const u32 active = 0x80146160u, freel = 0x80146138u;
    u32 v1 = pp_ld_u8(s4 + 8);
    if (v1 != 4 && v1 == 2) {
        u32 v0 = pp_ld_u32(s4 + 0xC);
        if (pp_ld_s8(v0 + 1) == 0) {
            u32 s0 = pp_ld_u32(active + 0xC);
            while (s0) {
                u32 t7 = pp_ld_u32(s0 + 0xC);
                u32 s1 = pp_ld_u32(s0 + 4);
                if (v0 == t7) {
                    pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(active), pp_ai(s0));
                    pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(freel), pp_ai(s0),
                              pp_ai(pp_ld_u32(freel + 8)));
                    v0 = pp_ld_u32(s4 + 0xC);
                }
                s0 = s1;
            }
            pp_st_u8(v0, 0);
            pp_st_u32(v0 + 8, 0);
            pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(freel), pp_ai(s4),
                      pp_ai(pp_ld_u32(freel + 8)));
            return;
        }
    }
    pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(active), pp_ai(s4),
              pp_ai(pp_ld_u32(active + 8)));
}

PPRet pp_thunk_audio_fade_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_audio_fade_control(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_fade_control = { "audio_fade_control", 0x800953CCu, "i", 'v', 32, pp_thunk_audio_fade_control, 'o' };
