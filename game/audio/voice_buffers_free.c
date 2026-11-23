/*
 * voice_buffers_free — frees the two voice-entity manager buffers.
 *
 * For each of the two buffers the sound system holds (the listener table and
 * the voice manager table) that is present, frees its heap block under the
 * heap lock and clears the pointer.
 *
 * ROM: 0x800C885C (188 bytes)
 * Native: the pointers are typed members of snd_buffers; the free is heap_free_locked (memory/heap_free_locked.c, native
 * Heap / Block objects), called directly with the block's payload pointer.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_heap_free_locked(void *payload);
void pp_voice_buffers_free(void);

void pp_voice_buffers_free(void)
{
    if (snd_buffers.listener != NULL)
        {
            pp_heap_free_locked(snd_buffers.listener);
            snd_buffers.listener = NULL;
        }
    if (snd_buffers.voice_manager != NULL)
        {
            pp_heap_free_locked(snd_buffers.voice_manager);
            snd_buffers.voice_manager = NULL;
        }
}
