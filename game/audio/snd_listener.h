/*
 * snd_listener.h -- the listener node a player holds (players[].listener).
 *
 * The handle is the listener node as a typed pointer (ListenerNode, the node snd_listener_add takes from the free list). "No listener" is a
 * value no node holds, so it is the pointer NAT_PTR_NONE of the address map (nat.h) and keeps the word -1 in the image; a node that
 * the imported state held before it was an object is a pointer-only value of its address and is made the object where a function works on it.
 * Code builds and reads these values only here.
 */
#ifndef SND_LISTENER_H
#define SND_LISTENER_H
#include "native/nat.h"


/* the handle of a player that has no listener */
static inline ListenerNode *snd_listener_none(void) { return (ListenerNode *)nat_map_host(0xFFFFFFFFu); }
/* the handle is "no listener" (the word -1 of the address map is NAT_PTR_NONE, which is no token) */
static inline int snd_listener_is_none(const ListenerNode *handle) { return handle == (const ListenerNode *)NAT_PTR_NONE; }
/* the node a handle names (a handle that is not "no listener") */
static inline ListenerNode *snd_listener_node(ListenerNode *handle)
{
    return nat_is_token(handle) ? (ListenerNode *)nat_obj_at(NAT_SID_ListenerNode, nat_map_n64(handle)) : handle;
}
#endif
