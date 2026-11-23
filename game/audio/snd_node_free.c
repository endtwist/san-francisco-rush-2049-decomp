/*
 * snd_node_free — returns a sound-source entity to its free list.
 *
 * Masks the entity's word at +12 with the snd_handle.index_mask and clears +16. If
 * the word at +20 is 1 and an owner entity is stored at +64, the owner is taken
 * off voice_entity_active_list if its byte +9 is set (and that byte cleared), pushed on
 * the front of voice_entity_free_list with byte +8 = 1, and +64 is cleared. If the
 * byte at +26 is 0, the entity is unlinked from the list recorded at +8 and
 * pushed on the front of snd_free_list, which is recorded there.
 *
 * list_insert_before and list_remove are the game's list primitives: lists have an indirect flag (byte 0), a doubly-linked flag (byte
 * 1), a count (+4), a head (+8) and a tail (+12). Insert places an object
 * before a given one, or appends it when none is given.
 *
 * ROM: 0x80095800 (184 bytes)
 * Native: the sound nodes and the voice entities are heap records linked through their first two words (typed pointers). The lists this function
 * touches are SndNodeList records (the sound playing, waiting and free lists; the list a node is on is the pointer in its owner word) and the voice
 * entity free and active lists, all passed to the game's list routines (native, game/memory) as (NatList *).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_sndnode.h"

void pp_snd_node_free(SndNode *effect);

/* Releases a sound node: clears its state, gives its voice entity back to the entity free list (when the node is a started voice, mode 1)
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
