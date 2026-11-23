/*
 * snd_node_alloc — takes a sound node from the free list and activates it.
 *
 * Removes the first node of the free list (snd_free_list) and gives it a new tag
 * (+12, the sound handle): the running counter snd_handle_80110254.source_serial shifted left by the
 * amount snd_handle.serial_shift, or'ed with the node's old index bits (mask snd_handle.index_mask).
 * The counter wraps back to 1 when it reaches the largest value that still fits.
 * The node's fields are reset (+64 = 0; +36, +40, +44 = 0.0; +32 = -1.0;
 * +48 = 1.0), it is moved to the head of the waiting list (snd_wait_list), and its
 * address is returned. The free list is assumed not to be empty.
 *
 * ROM: 0x80092278 (232 bytes)
 * Native: the node is a heap_800992AC_5440 object and the function returns it; the free list and the waiting list are SndNodeList records whose
 * head and tail are node pointers, and the unlink and the insert are the game's list routines (list_remove, list_insert_before). An empty free list
 * (the original stored through address 0) gives NULL and changes nothing.
 * Never called in the 22 sessions: the sound callers (snd_play, snd_start_cmd, voice_play_3d) take the node through this function.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_sndnode.h"

SndNode *pp_snd_node_alloc(void);

SndNode *pp_snd_node_alloc(void)
{
    SndNode *node = snd_free_list.head;

    if (node == NULL)
        return NULL;
    node->tag = ((u32)snd_handle_80110254.source_serial << ((u32)snd_handle.serial_shift & 31)) | (node->tag & (u32)snd_handle.index_mask);
    if (snd_handle_80110254.source_serial >= (~(u32)snd_handle.index_mask >> (((u32)snd_handle.serial_shift + 1) & 31)))
        snd_handle_80110254.source_serial = 1;
    else
        snd_handle_80110254.source_serial = snd_handle_80110254.source_serial + 1;
    node->camera = NULL;
    node->pos_x = 0.0f;
    node->pos_y = 0.0f;
    node->pos_z = 0.0f;
    node->start = -1.0f;
    node->pos_w = 1.0f;
    pp_list_remove((NatList *)&snd_free_list, node);
    pp_list_insert_before((NatList *)&snd_wait_list, node, snd_wait_list.head);
    node->owner_list = &snd_wait_list;
    return node;
}
