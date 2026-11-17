/*
 * macSetExternalKeyoff — MusyX: keys off a macro voice from outside.
 *
 * Looks the voice up from the low byte of `id` (416-byte states at
 * 0x8004BEB8) and, if its identifier still matches, sets its key-off flag
 * (bit 8 of offset 0x24) and returns 0. Returns -1 for id 0xFFFFFFFF or a
 * stale id.
 *
 * ROM: 0x80021700 (100 bytes)
 */
#include "pp_rt.h"

s32 pp_macSetExternalKeyoff(u32 id);

s32 pp_macSetExternalKeyoff(u32 id)
{
    {
        u32 voice;
        if (id != 4294967295u)
            {
                voice = 0x8004BEB8u + (id & 255) * 416u;
                if (pp_ld_u32(voice + 96 /*VoiceState.id60*/) == id)
                    {
                        pp_st_u32(voice + 36 /*VoiceState.flags24*/, pp_ld_u32(voice + 36 /*VoiceState.flags24*/) | 8);
                        return 0;
                    }
            }
        return -1;
    }
}

PPRet pp_thunk_macSetExternalKeyoff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_macSetExternalKeyoff(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_macSetExternalKeyoff = { "macSetExternalKeyoff", 0x80021700u, "i", 'i', 32, pp_thunk_macSetExternalKeyoff, 'g' };
