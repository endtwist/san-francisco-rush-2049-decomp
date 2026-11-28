/*
 * voice_free_list_init — MusyX synth: links all voices into the free list
 * (voice_free_links: previous, next, free flag; 0xFF ends), with head
 * voice_pool.free_head and tail voice_pool.free_tail.
 *
 * ROM: 0x8001F7EC (120 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "musyx_native.h"
#include "musyx.h"


void voice_free_list_init(void)
{
    u32 i;
    /* a voice count past the table writes the links past it, as the original's address arithmetic names them (ARRAY_AT) */
    for (i = 0; i < snd_voice_config.voice_count; i++) {
        ARRAY_AT(voice_free_links, i).previous = (u8)(i - 1);
        ARRAY_AT(voice_free_links, i).next = (u8)(i + 1);
        ARRAY_AT(voice_free_links, i).active = 1;
    }
    voice_free_links[0].previous = 255;
    ARRAY_AT(voice_free_links, (s32)snd_voice_config.voice_count - 1).next = 255;
    voice_pool.free_head = 0;
    voice_pool.free_tail = (u8)(snd_voice_config.voice_count - 1);
}
