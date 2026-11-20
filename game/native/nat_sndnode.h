/*
 * nat_sndnode.h -- the sound node free list and wait list (the node table of nat_snd.h): snd_node_alloc (ROM 0x80092278) with the
 * list routines it uses (ROM 0x8009211C list_remove, 0x80091FBC list_insert_before) for the two node lists. Both lists are
 * initialised direct and doubly linked (list_head_init in boot_gfx.c; nothing changes the flag bytes), so the helpers have that case
 * only and fault on a list with other flags. The head and tail words of the model are N64 address words; snd_node_at turns them into
 * the heap objects (nat_obj_at) and nat_map_n64 back. The wait list's head is the word `list2`.
 */
#ifndef NAT_SNDNODE_H
#define NAT_SNDNODE_H
#include "native/types.h"
#include "native/nat.h"

typedef heap_800992AC_5440 SndNode;

static SndNode *snd_node_at(u32 address)
{
    return address ? (SndNode *)nat_obj_at(NAT_SID_heap_800992AC_5440, address) : NULL;
}

/* unlinks `node` from the node list whose header words are given (a null node is ignored) */
static void snd_list_remove(u8 indirect, u8 doubly, u32 *count, u32 *head, u32 *tail, SndNode *node)
{
    SndNode *next, *prev;
    if (node == NULL)
        return;
    if (indirect != 0 || doubly != 1)
        pp_fault("sound list is not direct and doubly linked", ((u32)indirect << 8) | doubly);
    next = node->next_node;
    prev = node->prev_node;
    if (next)
        next->prev_node = prev;
    else
        *tail = nat_map_n64(prev);
    if (prev)
        prev->next_node = next;
    else
        *head = nat_map_n64(next);
    *count = *count - 1;
}

/* links `node` into the node list before `before` (null: at the tail) */
static void snd_list_insert_before(u8 indirect, u8 doubly, u32 *count, u32 *head, u32 *tail, SndNode *node, SndNode *before)
{
    if (node == NULL)
        return;
    if (indirect != 0 || doubly != 1)
        pp_fault("sound list is not direct and doubly linked", ((u32)indirect << 8) | doubly);
    if (before) {
        SndNode *prev = before->prev_node;
        if (prev)
            prev->next_node = node;
        else
            *head = nat_map_n64(node);
        node->prev_node = prev;
        before->prev_node = node;
    } else {
        SndNode *tail_node = snd_node_at(*tail);
        node->prev_node = tail_node;
        if (tail_node)
            tail_node->next_node = node;
        else
            *head = nat_map_n64(node);
        *tail = nat_map_n64(node);
    }
    node->next_node = before;
    *count = *count + 1;
}

/* takes a node from the free list, stamps a new generation into its handle, defaults its fields and moves it to the wait list */
static SndNode *snd_node_alloc(void)
{
    SndNode *node = snd_node_at(snd_free_list.head);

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
    snd_list_remove(snd_free_list.indirect, snd_free_list.doubly, &snd_free_list.count, &snd_free_list.head, &snd_free_list.tail, node);
    snd_list_insert_before(snd_wait_list.indirect, snd_wait_list.doubly, &snd_wait_list.count, &list2, &snd_wait_list.tail, node,
                           snd_node_at(list2));
    node->owner_list = nat_map_n64(&snd_wait_list);
    return node;
}

#endif
