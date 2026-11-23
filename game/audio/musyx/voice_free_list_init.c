/*
 * voice_free_list_init — MusyX synth: links all voices into the free list
 * (voice_free_links: previous, next, free flag; 0xFF ends), with head
 * voice_pool.free_head and tail voice_pool.free_tail.
 *
 * ROM: 0x8001F7EC (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_voice_free_list_init(void);

void pp_voice_free_list_init(void)
{
    u32 i;
    assert(snd_voice_config.voice_count >= 1 && snd_voice_config.voice_count <= MX_COUNT(voice_free_links));
    for (i = 0; i < snd_voice_config.voice_count; i++) {
        voice_free_links[i].previous = (u8)(i - 1);
        voice_free_links[i].next = (u8)(i + 1);
        voice_free_links[i].active = 1;
    }
    voice_free_links[0].previous = 255;
    voice_free_links[snd_voice_config.voice_count - 1].next = 255;
    voice_pool.free_head = 0;
    voice_pool.free_tail = (u8)(snd_voice_config.voice_count - 1);
}
