/*
 * nat_none.h -- the "none" value of a pointer member whose word is -1 when it names nothing, and pointer members the import left as pointer-only values.
 *
 * Some words of the game are either a record's address or -1 (a player's sound listener, an owner id of the record lists). The record is a typed
 * pointer; -1 is the pointer-only value of the address map (nat.h, tokens): the member keeps the word the image holds and no native code reads it as an
 * address. Native code builds and tests it only here.
 */
#ifndef NAT_NONE_H
#define NAT_NONE_H
#include "native/nat.h"

static inline void *nat_none_ptr(void) { return nat_map_host(0xFFFFFFFFu); }
static inline int nat_is_none_ptr(const void *p) { return p == NAT_PTR_NONE || (nat_is_token(p) && nat_map_n64(p) == 0xFFFFFFFFu); }   /* the word -1 maps to NAT_PTR_NONE, which is no token */
/* the object of struct `sid` that a pointer member names: a member the import resolved is the object, one it left as a pointer-only value (the object
 * was made after the import) is looked up by the address that value holds */
static inline void *nat_resolve_obj(void *p, s32 sid) { return p != NULL && nat_is_token(p) ? nat_obj_at(sid, nat_map_n64(p)) : p; }
#endif
