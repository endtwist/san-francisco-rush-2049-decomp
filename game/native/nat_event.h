/*
 * nat_event.h -- the two lists of sound event nodes (the free list at 0x80149808 and the active list at 0x80149860) on typed node pointers.
 *
 * Both lists are the game's generic list (list_insert_before / list_remove, game/memory) with direct links: a header of two flag bytes
 * (indirect, doubly), the count at +4 and the head and tail words at +8 and +12. The nodes are heap_800992AC_384 records whose first
 * two members are the next and previous node pointers; the head and tail words of the model stay N64 address words, so the helpers turn
 * them into nodes (event_node_at) and back (nat_map_n64). An indirect list does not occur (boot_gfx.c clears the flag of both).
 */
#ifndef NAT_EVENT_H
#define NAT_EVENT_H
#include "native/types.h"
#include "native/nat.h"

typedef heap_800992AC_384 EventNode;

static EventNode *event_node_at(u32 address)
{
    return address != 0 ? (EventNode *)nat_obj_at(NAT_SID_heap_800992AC_384, address) : NULL;
}

/* unlinks `node` from the event list whose header members are given (a null node is ignored) and counts it out */
static void event_list_remove(u8 indirect, u8 doubly, u32 *count, u32 *head, u32 *tail, EventNode *node)
{
    EventNode *current;
    EventNode *next;

    if (node == NULL)
        return;
    if (indirect != 0)
        pp_fault("event list is indirect", indirect);
    if (doubly) {
        EventNode *after = node->link_next;
        EventNode *before = node->link_prev;

        if (after != NULL)
            after->link_prev = before;
        else
            *tail = nat_map_n64(before);
        if (before != NULL)
            before->link_next = after;
        else
            *head = nat_map_n64(after);
    } else if (node == event_node_at(*head)) {
        *head = nat_map_n64(node->link_next);
        if (*head == 0)
            *tail = 0;
    } else {
        for (current = event_node_at(*head); current != NULL; current = next) {
            next = current->link_next;
            if (node == next) {
                current->link_next = node->link_next;
                if (node->link_next == NULL)
                    *tail = nat_map_n64(current);
                break;
            }
        }
    }
    *count = *count - 1;
}

/* links `node` into the event list before `before` (null: at the tail) and counts it in. The node's own next link is written last, so the
 * predecessor scan of a singly linked list sees the node's previous link when it continues after the splice. */
static void event_list_insert_before(u8 indirect, u8 doubly, u32 *count, u32 *head, u32 *tail, EventNode *node, EventNode *before)
{
    EventNode *current;
    EventNode *next;

    if (node == NULL)
        return;
    if (indirect != 0)
        pp_fault("event list is indirect", indirect);
    if (before != NULL) {
        if (doubly) {
            EventNode *before_prev = before->link_prev;

            if (before_prev != NULL)
                before_prev->link_next = node;
            else
                *head = nat_map_n64(node);
            node->link_prev = before_prev;
            before->link_prev = node;
        } else if (before == event_node_at(*head)) {
            *head = nat_map_n64(node);
        } else {
            current = event_node_at(*head);
            while (current != NULL) {
                next = current->link_next;
                if (before == next) {
                    current->link_next = node;
                    next = current->link_next;
                }
                current = next;
            }
        }
    } else {
        EventNode *last = event_node_at(*tail);

        if (doubly)
            node->link_prev = last;
        if (last != NULL)
            last->link_next = node;
        else
            *head = nat_map_n64(node);
        *tail = nat_map_n64(node);
    }
    node->link_next = before;
    *count = *count + 1;
}
#endif
