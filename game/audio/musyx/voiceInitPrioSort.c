/*
 * voiceInitPrioSort — MusyX synth: empties the priority lists.
 *
 * Marks every voice as not in a priority list, clears the 256 per-priority
 * list heads (voice_channel_head) and the list of used priority levels
 * (voice_group_list.head).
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
    assert(snd_voice_config.voice_count <= MX_COUNT(voice_priority_links));
    for (i = 0; i < snd_voice_config.voice_count; i++) {
        voice_priority_links[i].active = 0;
    }
    for (i = 0; i < 256; i++) {
        voice_channel_head[i].voice_index = 255;
    }
    voice_group_list.head = 65535;
}
