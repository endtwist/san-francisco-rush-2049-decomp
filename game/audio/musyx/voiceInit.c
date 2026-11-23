/*
 * voiceInit — MusyX synth: initialises the voice manager.
 *
 * Builds the voice free list and the priority tables and clears the two
 * class counts (voice_pool.external_in_use, voice_pool.sequenced_in_use).
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EE34 (104 bytes)  voiceInitPrioSort
 * ROM: 0x8001F7EC (120 bytes)  voice_free_list_init
 * ROM: 0x8001F864 (52 bytes)  voiceInit
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

static void pp_voiceInitPrioSort(void);
static void pp_voice_free_list_init(void);
void pp_voiceInit(void);

/* No priority level is used: every voice link inactive, no voice at any level, the list of used levels empty. */
static void pp_voiceInitPrioSort(void)
{
    u32 i;
    assert(snd_voice_config.voice_count <= MX_COUNT(voice_priority_links));
    for (i = 0; i < snd_voice_config.voice_count; i++)
        voice_priority_links[i].active = 0;
    for (i = 0; i < MX_COUNT(voice_channel_head); i++)
        voice_channel_head[i].voice_index = 255;
    voice_group_list.head = 65535;
}

/* All voices on the free list, in order. With no voice (voice_count 0) the loop does not run, link 0 gets previous 255 and the tail link
 * [count - 1] is the link before the table: its `next` byte is voice_free_links_prev_next[0], which receives 255, and the tail is 255. */
static void pp_voice_free_list_init(void)
{
    u32 i;
    u32 count = snd_voice_config.voice_count;
    assert(count <= MX_COUNT(voice_free_links));
    for (i = 0; i < count; i++) {
        voice_free_links[i].previous = (u8)(i - 1);
        voice_free_links[i].next = (u8)(i + 1);
        voice_free_links[i].active = 1;
    }
    voice_free_links[0].previous = 255;
    if (count != 0)
        voice_free_links[count - 1].next = 255;
    else
        voice_free_links_prev_next[0] = 255;
    voice_pool.free_head = 0;
    voice_pool.free_tail = (u8)(count - 1);
}

void pp_voiceInit(void)
{
    pp_voice_free_list_init();
    pp_voiceInitPrioSort();
    voice_pool.external_in_use = 0;
    voice_pool.sequenced_in_use = 0;
}
