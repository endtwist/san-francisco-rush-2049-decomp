/*
 * voice_buffers_free — frees the two voice-entity manager buffers.
 *
 * For each of the two buffers the sound system holds (snd_buffers.listener and snd_buffers.voice_manager) that is present, frees its heap block
 * under the heap lock and clears the pointer. The pool lists keep naming the freed records, as the original leaves them (snd_pools.h: the two
 * helpers are here, game_late_init uses them too).
 *
 * ROM: 0x800C885C (188 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"
#include "audio/snd_pools.h"

void pp_heap_free_locked(void *payload);

/* The pool members, as the state keeps them across the free of their blocks (nat_heap_stale_place: the stale records stay where they were). */
void snd_pool_words_save(SndPoolWords *w)
{
    const void *member[8] = { snd_listener_free_list.head, snd_listener_free_list.tail, snd_listener_list.head, snd_listener_list.tail,
                              voice_entity_free_list.head, voice_entity_free_list.tail, voice_entity_active_list.head, voice_entity_active_list.tail };
    int i;

    for (i = 0; i < 8; i++)
        w->place[i] = member[i] != NULL ? nat_heap_stale_place(member[i]) : NULL;
}

void snd_pool_words_restore(const SndPoolWords *w)
{
    snd_listener_free_list.head = (ListenerNode *)w->place[0];
    snd_listener_free_list.tail = (ListenerNode *)w->place[1];
    snd_listener_list.head = (ListenerNode *)w->place[2];
    snd_listener_list.tail = (ListenerNode *)w->place[3];
    voice_entity_free_list.head = (VoiceEntity *)w->place[4];
    voice_entity_free_list.tail = (VoiceEntity *)w->place[5];
    voice_entity_active_list.head = (VoiceEntity *)w->place[6];
    voice_entity_active_list.tail = (VoiceEntity *)w->place[7];
}

void voice_buffers_free(void)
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
