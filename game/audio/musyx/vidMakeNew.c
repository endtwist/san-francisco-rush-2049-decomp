/*
 * vidMakeNew — MusyX synth: gives a voice a new public id.
 *
 * Takes the next unused id from the counter, takes a node from the free list
 * and inserts it in the sorted used list with the voice's internal id as its
 * value, and links the voice to the node (offset 0x18). Returns the id, or
 * 0xFFFFFFFF if no node is free.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EAEC (36 bytes)  vid_next_id
 * ROM: 0x8001ECE0 (276 bytes)  vidMakeNew
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

static u32 pp_vid_next_id(void);
u32 pp_vidMakeNew(VoiceState *state);

/* The next public id; 0xFFFFFFFF is the "no id" value and is skipped. */
static u32 pp_vid_next_id(void)
{
    u32 value;
    do {
        value = vid_list.next_id++;
    } while (value == 4294967295u);
    return value;
}

/* Gives the voice a public id: a node of the free list goes into the sorted used list with the voice's internal id as its value.
 * Returns the id, or 0xFFFFFFFF when no node is free. */
u32 pp_vidMakeNew(VoiceState *state)
{
    VidNode *current;
    VidNode *previous;
    VidNode *node;
    u32 key;
    key = pp_vid_next_id();
    previous = NULL;
    for (current = vid_list.head; current != NULL; current = current->next) {
        if (key < current->key)
            break;
        if (key == current->key)
            key = pp_vid_next_id();
        previous = current;
    }
    node = vid_list.free_nodes;
    if (node == NULL)
        return 4294967295u;
    vid_list.free_nodes = vid_list.free_nodes->next;
    if (vid_list.free_nodes != NULL)
        vid_list.free_nodes->previous = NULL;
    if (previous == NULL)
        vid_list.head = node;
    else
        previous->next = node;
    node->previous = previous;
    node->next = current;
    if (current != NULL)
        current->previous = node;
    node->key = key;
    node->value = (s32)state->identifier;
    state->entry18 = node;
    return key;
}

PPRet pp_thunk_vidMakeNew(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_vidMakeNew((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_vidMakeNew = { "vidMakeNew", 0x8001ECE0u, "i", 'i', 32, pp_thunk_vidMakeNew, 'g' };
