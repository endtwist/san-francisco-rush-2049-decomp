/*
 * nat_sndnode.h -- the lists of sound nodes and voice entities, as typed records.
 *
 * The three sound node lists (snd_free_list, snd_playing_list, snd_wait_list: SndNodeList) hold their head and tail as SndNode pointers, a node
 * names the list it is on in owner_list (a SndNodeList pointer), and the two voice entity lists (voice_entity_free_list,
 * voice_entity_active_list) hold VoiceEntity pointers. Nodes and entities begin with their two link pointers (next, prev), so the game's list
 * routines (list_insert_before / list_remove, native in game/memory) work on them directly: a list is passed as (NatList *)&list.
 * pp_snd_node_alloc (audio/snd_node_alloc.c, ROM 0x80092278) takes a node from the free list and puts it on the waiting list.
 */
#ifndef NAT_SNDNODE_H
#define NAT_SNDNODE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_list.h"

typedef heap_800992AC_5440 SndNode;
typedef heap_800C84FC_2816 VoiceEntity;

NAT_LIST_CHECK(SndNodeList, head, tail);
NAT_LIST_CHECK(voice_entity_free_list_t, head, tail);
NAT_LIST_CHECK(voice_entity_active_list_t, head, tail);

SndNode *pp_snd_node_alloc(void);

/* takes a node from the free list, stamps a new generation into its handle, defaults its fields and moves it to the wait list */
static inline SndNode *snd_node_alloc(void)
{
    return pp_snd_node_alloc();
}

#endif
