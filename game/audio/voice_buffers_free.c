/*
 * voice_buffers_free — frees the two voice-entity manager buffers.
 *
 * For each of the two buffers the sound system holds (the listener table and
 * the voice manager table) that is present, frees its heap block under the
 * heap lock and clears the pointer.
 *
 * ROM: 0x800C885C (188 bytes)
 * Native: the pointers are typed members of snd_buffers; the free is heap_free_locked (memory/heap_free_locked.c, native
 * Heap / Block objects), called directly with the block's payload address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_heap_free_locked(u32 address);
void pp_voice_buffers_free(void);

void pp_voice_buffers_free(void)
{
    if (snd_buffers.listener != NULL)
        {
            pp_heap_free_locked(nat_map_n64(snd_buffers.listener));
            snd_buffers.listener = NULL;
        }
    if (snd_buffers.voice_manager != NULL)
        {
            pp_heap_free_locked(nat_map_n64(snd_buffers.voice_manager));
            snd_buffers.voice_manager = NULL;
        }
}

PPRet pp_thunk_voice_buffers_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_buffers_free();
    return r;
}
const PPPortInfo pp_info_voice_buffers_free = { "voice_buffers_free", 0x800C885Cu, "", 'v', 32, pp_thunk_voice_buffers_free, 'g' };
