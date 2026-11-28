/*
 * index_union.h -- a model member that holds a record pointer or a small index.
 */
#ifndef NATIVE_INDEX_UNION_H
#define NATIVE_INDEX_UNION_H
#include <stdint.h>

/* A union of a record pointer and an index (the original keeps both in one word: an owner's address or a table row). An index is held as the integer
 * itself; a word below INDEX_WORDS is an index (no record of the game lies in the first 64 KB of the console memory, and no host object at a host address
 * below it), -1 is none (PTR_NONE). */
#define INDEX_WORDS 0x10000u
typedef union IndexUnion { void *owner; intptr_t index; } IndexUnion;
static inline int index_union_is_index(IndexUnion u) { return (uintptr_t)u.index < INDEX_WORDS || u.index == -1; }

#endif
