/*
 * voice_entity_alloc — takes a free voice entity from the free list.
 *
 * Returns 0 when the free list at 0x801461B0 is empty. Otherwise unlinks
 * its first entity (the list_remove of ROM 0x8009211C), clears the byte at +8
 * of the entity and returns it. The only caller is voice_play_3d.
 *
 * ROM: 0x800AED20 (68 bytes)
 * Native: the free list head word of the model names a voice entity (a heap object); the entity is a typed pointer here and the unlinking is
 * done on the entities: the free list is initialised direct and doubly linked (snd_listener_voice_pools_init.c; nothing changes the flag bytes),
 * the only case this handles; any other flag faults. The prev and tail words are address words of the model.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

typedef heap_800C84FC_2816 VoiceEntity;

VoiceEntity *pp_voice_entity_alloc(void);

/* Unlinks `entity` from the free list: the neighbours take each other's links, the list's head or tail takes the entity's link, and the count drops. */
static void free_list_remove(VoiceEntity *entity)
{
    VoiceEntity *next = entity->next;
    VoiceEntity *prev = entity->prev != 0 ? (VoiceEntity *)nat_obj_at(NAT_SID_heap_800C84FC_2816, entity->prev) : NULL;

    if (voice_entity_free_list.indirect != 0 || voice_entity_free_list.doubly != 1)
        pp_fault("voice entity free list is not direct and doubly linked",
                 ((u32)voice_entity_free_list.indirect << 8) | voice_entity_free_list.doubly);
    if (next != NULL)
        next->prev = entity->prev;
    else
        voice_entity_free_list.tail = entity->prev;
    if (prev != NULL)
        prev->next = next;
    else
        voice_entity_free_list.head = nat_map_n64(next);
    voice_entity_free_list.count = voice_entity_free_list.count - 1;
}

/* The first entity of the free list, unlinked and marked not active; NULL when the list is empty. */
VoiceEntity *pp_voice_entity_alloc(void)
{
    VoiceEntity *entity;

    if (voice_entity_free_list.head == 0)
        return NULL;
    entity = (VoiceEntity *)nat_obj_at(NAT_SID_heap_800C84FC_2816, voice_entity_free_list.head);
    free_list_remove(entity);
    entity->active = 0;
    return entity;
}
