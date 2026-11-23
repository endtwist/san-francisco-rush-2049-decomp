/*
 * snd_listener.h -- the listener node a player holds (players[].handle_44).
 *
 * The handle is the listener node as a typed pointer (heap_800C84FC_320, the node snd_listener_add takes from the free list). "No listener" is a
 * value no node holds, so it is the pointer-only value of -1 of the address map (nat.h, tokens) and keeps the word -1 in the image; a node that
 * the imported state held before it was an object is a pointer-only value of its address and is made the object where a function works on it.
 * Native code builds and reads these values only here.
 */
#ifndef SND_LISTENER_H
#define SND_LISTENER_H
#include "native/nat.h"

typedef heap_800C84FC_320 ListenerNode;

/* the handle of a player that has no listener */
static inline ListenerNode *snd_listener_none(void) { return (ListenerNode *)nat_map_host(0xFFFFFFFFu); }
/* the handle is "no listener" */
static inline int snd_listener_is_none(const ListenerNode *handle) { return nat_is_token(handle) && nat_map_n64(handle) == 0xFFFFFFFFu; }
/* the node a handle names (a handle that is not "no listener") */
static inline ListenerNode *snd_listener_node(ListenerNode *handle)
{
    return nat_is_token(handle) ? (ListenerNode *)nat_obj_at(NAT_SID_heap_800C84FC_320, nat_map_n64(handle)) : handle;
}
#endif
