/*
 * snd_node_alloc — takes a sound node from the free list and activates it.
 *
 * Removes the first node of the free list 0x80143FF8 and gives it a new tag
 * (+12, the sound handle): the running counter 0x80110254 shifted left by the
 * amount at 0x801460F8, or'ed with the node's old index bits (mask 0x80146104).
 * The counter wraps back to 1 when it reaches the largest value that still fits.
 * The node's fields are reset (+64 = 0; +36, +40, +44 = 0.0; +32 = -1.0;
 * +48 = 1.0), it is moved to the head of the waiting list 0x80144C50, and its
 * address is returned. The free list is assumed not to be empty.
 *
 * ROM: 0x80092278 (232 bytes)
 * Native: the node is a heap_800992AC_5440 object and the function returns it (the model keeps the list heads as address words, so it is made with
 * nat_obj_at). Both lists are initialised direct and doubly linked (list_head_init in boot_gfx.c; nothing changes the flag bytes), so the
 * unlink and the insert have that case only and fault on a list with other flags. An empty free list (the original stored through address 0)
 * gives NULL and changes nothing. The waiting list's head is the word `list2`.
 * Never called in the 22 sessions: the sound callers (snd_play, snd_start_cmd, voice_play_3d) carry static copies of this function.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

typedef heap_800992AC_5440 SndNode;

SndNode *pp_snd_node_alloc(void);

static SndNode *node_at(u32 address)
{
    return address ? (SndNode *)nat_obj_at(NAT_SID_heap_800992AC_5440, address) : NULL;
}

/* the header words of a node list of the model */
typedef struct NodeList {
    u8 *indirect;
    u8 *doubly;
    u32 *count;
    u32 *head;
    u32 *tail;
} NodeList;

static void list_check(const NodeList *l)
{
    if (*l->indirect != 0 || *l->doubly != 1)
        pp_fault("list is not direct and doubly linked", ((u32)*l->indirect << 8) | *l->doubly);
}

/* list_remove @ 0x8009211C for a direct doubly linked list */
static void node_remove(const NodeList *l, SndNode *node)
{
    if (node == NULL)
        return;
    list_check(l);
    if (node->next_node)
        node->next_node->prev_node = node->prev_node;
    else
        *l->tail = nat_map_n64(node->prev_node);
    if (node->prev_node)
        node->prev_node->next_node = node->next_node;
    else
        *l->head = nat_map_n64(node->next_node);
    *l->count = *l->count - 1;
}

/* list_insert_before @ 0x80091FBC for a direct doubly linked list: before `before`, or at the tail when it is NULL */
static void node_insert_before(const NodeList *l, SndNode *node, SndNode *before)
{
    if (node == NULL)
        return;
    list_check(l);
    if (before) {
        if (before->prev_node)
            before->prev_node->next_node = node;
        else
            *l->head = nat_map_n64(node);
        node->prev_node = before->prev_node;
        before->prev_node = node;
    } else {
        SndNode *tail = node_at(*l->tail);

        node->prev_node = tail;
        if (tail)
            tail->next_node = node;
        else
            *l->head = nat_map_n64(node);
        *l->tail = nat_map_n64(node);
    }
    node->next_node = before;
    *l->count = *l->count + 1;
}

SndNode *pp_snd_node_alloc(void)
{
    NodeList free_l = { &snd_free_list.indirect, &snd_free_list.doubly, &snd_free_list.count, &snd_free_list.head, &snd_free_list.tail };
    NodeList wait_l = { &snd_wait_list.indirect, &snd_wait_list.doubly, &snd_wait_list.count, &list2, &snd_wait_list.tail };
    SndNode *node = node_at(snd_free_list.head);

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
    node_remove(&free_l, node);
    node_insert_before(&wait_l, node, node_at(list2));
    node->owner_list = nat_map_n64(&snd_wait_list);
    return node;
}

PPRet pp_thunk_snd_node_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        SndNode *node = pp_snd_node_alloc();
        r.i = node ? nat_map_n64(node) : 0;
    }
    return r;
}
const PPPortInfo pp_info_snd_node_alloc = { "snd_node_alloc", 0x80092278u, "", 'i', 32, pp_thunk_snd_node_alloc, 'g' };
