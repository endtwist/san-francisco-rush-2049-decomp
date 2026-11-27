/*
 * snd_pools.h -- the list words of the listener and voice record pools when their blocks are freed (game_late_init without the Expansion Pak,
 * voice_buffers_free).
 *
 * snd_listener_voice_pools_init makes the records over two heap blocks and chains them into four lists (snd_listener_free_list, snd_listener_list,
 * voice_entity_free_list, voice_entity_active_list). Freeing a block ends its records (heap_free), but the original does not clear the lists: their
 * head and tail words keep naming records of the freed blocks until snd_listener_voice_pools_init sets them again (no code walks them before: the
 * pools are gone, snd_buffers.listener / .voice_manager are NULL). snd_pool_words_save takes the eight places before the free (nat_heap_stale_place);
 * snd_pool_words_restore points the members at those places again afterwards (where no record stands any more), so the words stay the
 * original's. Both are defined in voice_buffers_free.c.
 */
#ifndef SND_POOLS_H
#define SND_POOLS_H
#include "native/types.h"

typedef struct SndPoolWords {
    void *place[8];     /* the head and tail of snd_listener_free_list, snd_listener_list, voice_entity_free_list, voice_entity_active_list */
} SndPoolWords;

void snd_pool_words_save(SndPoolWords *w);
void snd_pool_words_restore(const SndPoolWords *w);
#endif
