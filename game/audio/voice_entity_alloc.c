/*
 * voice_entity_alloc — takes a free voice entity from the free list.
 *
 * Returns 0 when the free list (voice_entity_free_list) is empty. Otherwise unlinks
 * its first entity (the game's list_remove), clears the byte at +8
 * of the entity and returns it. The only caller is voice_play_3d.
 *
 * ROM: 0x800AED20 (68 bytes)
 * Native: the free list's head is the voice entity (a heap object), its neighbours are typed links, and the unlinking is the game's list
 * routine (list_remove) on the list record.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_sndnode.h"

VoiceEntity *pp_voice_entity_alloc(void);

/* The first entity of the free list, unlinked and marked not active; NULL when the list is empty. */
VoiceEntity *pp_voice_entity_alloc(void)
{
    VoiceEntity *entity = voice_entity_free_list.head;

    if (entity == NULL)
        return NULL;
    pp_list_remove((NatList *)&voice_entity_free_list, entity);
    entity->active = 0;
    return entity;
}
