/*
 * heap_poison — fills memory with the 0x7FFF0BAD pattern.
 *
 * Writes the word 0x7FFF0BAD to (size >> 2) consecutive words. heap_free uses it on freed payloads
 * and absorbed block headers: heap_poison_range is that call on the freed bytes, which writes the
 * pattern into the heap's arena bytes. pp_heap_poison fills a buffer.
 *
 * ROM: 0x80095EC0 (52 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"

#define HEAP_POISON_WORD 0x7FFF0BADu

void pp_heap_poison(u32 *words, u32 size);
void heap_poison_range(Heap *h, u32 pos, u32 size);

/* Fills the first size / 4 words of a freed block with the poison pattern 0x7FFF0BAD. */
void pp_heap_poison(u32 *words, u32 size)
{
    u32 i;
    for (i = 0; i < (size >> 2); i++)
        words[i] = HEAP_POISON_WORD;
}

/* heap_poison on the freed bytes [pos, pos + size) of heap h (a payload or an absorbed header, as heap_free knows it from the block): the first
 * size / 4 words of the arena there take the pattern, in the original's byte order, and so do the statics the model holds over them (nat_roots_poison:
 * an overlay's statics are those bytes in the original). */
void heap_poison_range(Heap *h, u32 pos, u32 size)
{
    u8 *d = nat_heap_place(h, pos);
    u32 i;
    for (i = 0; i < (size >> 2); i++) {
        d[4 * i] = (u8)(HEAP_POISON_WORD >> 24);
        d[4 * i + 1] = (u8)(HEAP_POISON_WORD >> 16);
        d[4 * i + 2] = (u8)(HEAP_POISON_WORD >> 8);
        d[4 * i + 3] = (u8)HEAP_POISON_WORD;
    }
    nat_roots_poison(h->origin + pos, size & ~3u, HEAP_POISON_WORD);   /* the statics of the model over the bytes (an overlay's) read the poison too */
}
