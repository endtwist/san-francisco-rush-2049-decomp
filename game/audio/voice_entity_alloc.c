/*
 * voice_entity_alloc — takes a free voice entity from the free list.
 *
 * Returns 0 when the free list at 0x801461B0 is empty. Otherwise unlinks
 * its first entity (list_remove, ROM 0x8009211C), clears the byte at +8 of
 * the entity and returns it. The only caller is voice_play_3d.
 *
 * ROM: 0x800AED20 (68 bytes)
 * Native: the free list head word of the model names a voice entity (a heap object); the entity is a typed pointer here and the list work stays
 * with list_remove, which takes the list header and the record by address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

typedef heap_800C84FC_2816 VoiceEntity;

VoiceEntity *pp_voice_entity_alloc(void);

/* The first entity of the free list, unlinked and marked not active; NULL when the list is empty. */
VoiceEntity *pp_voice_entity_alloc(void)
{
    VoiceEntity *entity;

    if (voice_entity_free_list.head == 0)
        return NULL;
    entity = (VoiceEntity *)nat_obj_at(NAT_SID_heap_800C84FC_2816, voice_entity_free_list.head);
    list_remove(nat_map_n64(&voice_entity_free_list), nat_map_n64(entity));
    entity->active = 0;
    return entity;
}

PPRet pp_thunk_voice_entity_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    VoiceEntity *entity = pp_voice_entity_alloc();

    r.i = entity != NULL ? nat_map_n64(entity) : 0;
    return r;
}
const PPPortInfo pp_info_voice_entity_alloc = { "voice_entity_alloc", 0x800AED20u, "", 'i', 32, pp_thunk_voice_entity_alloc, 'g' };
