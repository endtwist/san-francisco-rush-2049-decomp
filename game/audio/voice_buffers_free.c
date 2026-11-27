/*
 * voice_buffers_free — frees the two voice-entity manager buffers.
 *
 * For each of the two buffers the sound system holds (snd_buffers.listener and snd_buffers.voice_manager) that is present, frees its heap block
 * under the heap lock and clears the pointer. The pool lists keep naming the freed records, as the original leaves them (snd_pools.h).
 *
 * ROM: 0x800C885C (188 bytes)
 */
#include "native/types.h"
#include "audio/snd_pools.h"

void pp_heap_free_locked(void *payload);

void pp_voice_buffers_free(void)
{
    SndPoolWords pool_words;

    snd_pool_words_save(&pool_words);
    if (snd_buffers.listener != NULL) {
        pp_heap_free_locked(snd_buffers.listener);
        snd_buffers.listener = NULL;
    }
    if (snd_buffers.voice_manager != NULL) {
        pp_heap_free_locked(snd_buffers.voice_manager);
        snd_buffers.voice_manager = NULL;
    }
    snd_pool_words_restore(&pool_words);
}
