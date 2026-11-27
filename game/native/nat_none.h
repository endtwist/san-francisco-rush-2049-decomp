/*
 * nat_none.h -- the "none" value of a pointer member whose word is -1 when it names nothing.
 *
 * Some words of the game are either a record's address or -1 (a player's sound listener). The record is a typed pointer; -1 is NAT_PTR_NONE (nat.h),
 * the pointer the serializer reads and writes as the word -1. Native code builds and tests it only here.
 */
#ifndef NAT_NONE_H
#define NAT_NONE_H
#include "native/nat.h"

static inline void *nat_none_ptr(void) { return NAT_PTR_NONE; }
static inline int nat_is_none_ptr(const void *p) { return p == NAT_PTR_NONE; }
#endif
