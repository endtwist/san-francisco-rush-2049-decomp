/*
 * music_start — starts song n through the MusyX sequencer.
 *
 * Takes the song number n (the second argument is unused). Does nothing while
 * the byte 0x80151960 is nonzero. Otherwise, when no song is playing (handle
 * 0x8011EAA0 is -1) or n differs from the current song (0x80151A6C), it
 * requests resource n + 10, activates its slot (kept in 0x80151AD4), pushes the
 * song's sound group with sndPushGroup and starts the sequence with
 * sndSeqPlayEx, storing the new handle and n. A song that is already playing
 * is left alone; the previous song is not stopped here.
 *
 * ROM: 0x800979A0 (292 bytes)
 */
#include "pp_rt.h"

void pp_music_start(s32 arg0, s32 arg1);

void pp_music_start(s32 arg0, s32 arg1)
{
    {
        u32 e;
        if (pp_ld_u8(0x80151960u) == 0)
            {
                if (pp_ld_s32(0x8011EAA0u) == -1 || arg0 != pp_ld_s32(0x80151A6Cu))
                    {
                        pp_st_s32(0x80151AD4u, (s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(arg0 + 10)), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0)));
                        pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)pp_ld_s32(0x80151AD4u)));
                        pp_st_u32(0x80151ADCu, pp_call_i(0x80096298u, "i", "res_slot_data_get", 1, pp_ai((u32)pp_ld_s32(0x80151AD4u))));
                        e = 0x8011F070u + (u32)arg0 * 4u;
                        (s32)pp_call_i(0x8001536Cu, "iiiii", "sndPushGroup", 5, pp_ai(pp_ld_u32(0x80152464u)), pp_ai(pp_ld_u16(e + 2 /*SeqEntry.h2*/)), pp_ai(pp_ld_u32(0x801525FCu)), pp_ai(pp_ld_u32(0x80152690u)), pp_ai(pp_ld_u32(0x801526D8u)));
                        pp_st_s32(0x8011EAA0u, (s32)pp_call_i(0x800156E8u, "iiii", "sndSeqPlayEx", 4, pp_ai(pp_ld_u16(e + 2 /*SeqEntry.h2*/)), pp_ai((u16)arg0), pp_ai(pp_ld_u32(0x80151ADCu)), pp_ai(0)));
                        pp_st_s32(0x80151A6Cu, arg0);
                    }
            }
    }
}

PPRet pp_thunk_music_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_start((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_music_start = { "music_start", 0x800979A0u, "ii", 'v', 32, pp_thunk_music_start, 'g' };
