/*
 * snd_node_free — returns a sound node to its free list.
 *
 * Masks the node's tag with snd_handle.index_mask and clears its state. If the node is a started voice (mode 1) and has an owner voice entity,
 * the entity is taken off voice_entity_active_list if it is queued (and the flag cleared), pushed on the front of voice_entity_free_list and
 * marked active, and the node's entity link is cleared. If no command for the node is pending (msg_count is 0), the node is unlinked from its
 * list and pushed on the front of snd_free_list, which becomes its owner list.
 *
 * list_insert_before and list_remove are the game's list primitives: a list has an indirect flag, a doubly-linked flag, a count, a head and a
 * tail. Insert places an object before a given one, or appends it when none is given. The lists are NatList records passed to them as (NatList *).
 *
 * ROM: 0x80095800 (184 bytes)
 */
#include "native/types.h"
#include "native/nat_sndnode.h"

void pp_snd_node_free(SndNode *effect);

/* Releases a sound node: clears its state, gives its voice entity back to the entity free list (when the node is a started voice)
 * and, when no command for it is pending, moves it from its list to the node free list. */
void pp_snd_node_free(SndNode *effect)
{
    effect->tag = effect->tag & (u32)snd_handle.index_mask;
    effect->state_s32 = 0;
    if (effect->mode == 1) {
        VoiceEntity *owner = effect->camera;

        if (owner != NULL) {
            if (owner->queued) {
                pp_list_remove((NatList *)&voice_entity_active_list, owner);
                owner->queued = 0;
            }
            pp_list_insert_before((NatList *)&voice_entity_free_list, owner, voice_entity_free_list.head);
            owner->active = 1;
            effect->camera = NULL;
        }
    }
    if (!effect->msg_count) {
        pp_list_remove((NatList *)effect->owner_list, effect);
        pp_list_insert_before((NatList *)&snd_free_list, effect, snd_free_list.head);
        effect->owner_list = &snd_free_list;
    }
}
