/*
 * voiceFree — MusyX synth: returns a voice to the free pool.
 *
 * Removes it from its priority list, clears its macro pointer and priority,
 * and, if it is not already on the free list (voice_pool.free_head,
 * voice_pool.free_tail), appends it there and lowers the class count
 * (voice_pool.external_in_use, otherwise voice_pool.sequenced_in_use). The voice's identifier is set to
 * 0xFFFFFFFF.
 *
 * ROM: 0x8001F6EC (256 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


/* Returns the voice to the pool: off its priority list, no macro, and (unless already free) appended to the free list. */
void voiceFree(VoiceState *state)
{
    u32 index;
    ChannelLink *link;
    voiceRemovePriority(state);
    index = state->identifier & 0xFF;
    link = &ARRAY_AT(voice_free_links, index);   /* an identifier past the links names what follows them, as in the original */
    state->macro_start = NULL;
    state->priority_level = 0;
    if (link->active == 0) {
        link->active = 1;
        if (voice_pool.free_head != 255) {
            link->previous = voice_pool.free_tail;
            link->next = 255;
            ARRAY_AT(voice_free_links, voice_pool.free_tail).next = (u8)index;
        } else {
            voice_pool.free_head = (u8)index;
            link->next = 255;
            link->previous = 255;
        }
        voice_pool.free_tail = (u8)index;
        if (state->external)
            voice_pool.external_in_use = (u8)(voice_pool.external_in_use - 1);
        else
            voice_pool.sequenced_in_use = (u8)(voice_pool.sequenced_in_use - 1);
    }
    state->identifier = 0xFFFFFFFFu;
}
