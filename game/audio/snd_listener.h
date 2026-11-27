/*
 * snd_listener.h -- the listener node a player holds (players[].listener).
 *
 * The handle is the listener node as a typed pointer (ListenerNode, the node snd_listener_add takes from the free list). "No listener" is a
 * value no node holds: the pointer NAT_PTR_NONE (nat.h), which keeps the word -1 in the image. Code builds and tests that value only here.
 */
#ifndef SND_LISTENER_H
#define SND_LISTENER_H
#include "native/nat.h"
#include "native/nat_table.h"


/* the handle of a player that has no listener */
static inline ListenerNode *snd_listener_none(void) { return (ListenerNode *)NAT_PTR_NONE; }
/* the handle is "no listener" (the word -1 of the address map is NAT_PTR_NONE, which is no token) */
static inline int snd_listener_is_none(const ListenerNode *handle) { return handle == (const ListenerNode *)NAT_PTR_NONE; }
/* the node a handle names (a handle that is not "no listener") */
static inline ListenerNode *snd_listener_node(ListenerNode *handle)
{
    return nat_is_token(handle) ? NAT_RECORD_AT(ListenerNode, handle) : handle;
}
#endif
