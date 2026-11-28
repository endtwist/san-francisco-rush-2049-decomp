/*
 * none.h -- the "none" value of a pointer member whose word is -1 when it names nothing.
 *
 * Some words of the game are either a record's address or -1 (a player's sound listener). The record is a typed pointer; -1 is PTR_NONE (layout.h),
 * the pointer the serializer reads and writes as the word -1. Native code builds and tests it only here.
 */
#ifndef NATIVE_NONE_H
#define NATIVE_NONE_H
#include "native/layout.h"

static inline void *none_ptr(void) { return PTR_NONE; }
static inline int is_none_ptr(const void *p) { return p == PTR_NONE; }
#endif
