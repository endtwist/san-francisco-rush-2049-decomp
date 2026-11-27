/*
 * snd_pools.h -- the list words of the listener and voice record pools when their blocks are freed (game_late_init without the Expansion Pak,
 * voice_buffers_free).
 *
 * snd_listener_voice_pools_init makes the records over two heap blocks and chains them into four lists (snd_listener_free_list, snd_listener_list,
 * voice_entity_free_list, voice_entity_active_list). Freeing a block ends its records (heap_free), but the original does not clear the lists: their
 * head and tail words keep naming records of the freed blocks until snd_listener_voice_pools_init sets them again (no code walks them before: the
 * pools are gone, snd_buffers.listener / .voice_manager are NULL). snd_pool_words_save takes the addresses before the free; snd_pool_words_restore
 * points the members at those addresses again afterwards (nat_map_host of an address where no record stands any more), so the words stay the
 * original's.
 */
#ifndef SND_POOLS_H
#define SND_POOLS_H
#include "native/types.h"
#include "native/nat.h"

typedef struct SndPoolWords {
    u32 listener_free_head, listener_free_tail, listener_head, listener_tail;
    u32 voice_free_head, voice_free_tail, voice_head, voice_tail;
} SndPoolWords;

static inline void snd_pool_words_save(SndPoolWords *w)
{
    w->listener_free_head = nat_map_n64(snd_listener_free_list.head);
    w->listener_free_tail = nat_map_n64(snd_listener_free_list.tail);
    w->listener_head = nat_map_n64(snd_listener_list.head);
    w->listener_tail = nat_map_n64(snd_listener_list.tail);
    w->voice_free_head = nat_map_n64(voice_entity_free_list.head);
    w->voice_free_tail = nat_map_n64(voice_entity_free_list.tail);
    w->voice_head = nat_map_n64(voice_entity_active_list.head);
    w->voice_tail = nat_map_n64(voice_entity_active_list.tail);
}

static inline void snd_pool_words_restore(const SndPoolWords *w)
{
    snd_listener_free_list.head = (ListenerNode *)nat_map_host(w->listener_free_head);
    snd_listener_free_list.tail = (ListenerNode *)nat_map_host(w->listener_free_tail);
    snd_listener_list.head = (ListenerNode *)nat_map_host(w->listener_head);
    snd_listener_list.tail = (ListenerNode *)nat_map_host(w->listener_tail);
    voice_entity_free_list.head = (VoiceEntity *)nat_map_host(w->voice_free_head);
    voice_entity_free_list.tail = (VoiceEntity *)nat_map_host(w->voice_free_tail);
    voice_entity_active_list.head = (VoiceEntity *)nat_map_host(w->voice_head);
    voice_entity_active_list.tail = (VoiceEntity *)nat_map_host(w->voice_tail);
}
#endif
