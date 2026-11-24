/*
 * voiceInit — MusyX synth: initialises the voice manager.
 *
 * Builds the voice free list and the priority tables and clears the two
 * class counts (voice_pool.external_in_use, voice_pool.sequenced_in_use).
 *
 * Also holds a local copy of voice_free_list_init.
 *
 * ROM: 0x8001F7EC (120 bytes)  voice_free_list_init
 * ROM: 0x8001F864 (52 bytes)  voiceInit
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"

static void voice_free_list_init_local(void);

/* All voices on the free list, in order. With no voice (voice_count 0) the loop does not run, link 0 gets previous 255 and the tail link
 * [count - 1] is the link before the table: its `next` byte is voice_free_links_prev_next[0], which receives 255, and the tail is 255. */
static void voice_free_list_init_local(void)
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
    voice_free_list_init_local();
    pp_voiceInitPrioSort();
    voice_pool.external_in_use = 0;
    voice_pool.sequenced_in_use = 0;
}
