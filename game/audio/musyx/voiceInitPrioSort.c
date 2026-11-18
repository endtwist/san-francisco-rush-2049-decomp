/*
 * voiceInitPrioSort — MusyX synth: empties the priority lists.
 *
 * Marks every voice as not in a priority list, clears the 256 per-priority
 * list heads (0x80050548) and the list of used priority levels (head
 * 0x80050A48).
 *
 * ROM: 0x8001EE34 (104 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_voiceInitPrioSort(void);

void pp_voiceInitPrioSort(void)
{
    u32 i;
    assert(snd_engine_8004FA18.voice_count <= MX_COUNT(arr_800504C8));
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        arr_800504C8[i].active = 0;
    }
    for (i = 0; i < 256; i++) {
        voice_channel_head[i].voice_index = 255;
    }
    voice_group_list.head = 65535;
}

PPRet pp_thunk_voiceInitPrioSort(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceInitPrioSort();
    return r;
}
const PPPortInfo pp_info_voiceInitPrioSort = { "voiceInitPrioSort", 0x8001EE34u, "", 'v', 32, pp_thunk_voiceInitPrioSort, 'g' };
