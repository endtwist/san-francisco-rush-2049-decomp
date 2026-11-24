/*
 * heap_poison — fills memory with the 0x7FFF0BAD pattern.
 *
 * Writes the word 0x7FFF0BAD to (size >> 2) consecutive words. heap_free uses it on freed payloads
 * and absorbed block headers: heap_poison_range is that call on the freed bytes, which writes the
 * pattern as words of the state (a word that a member holds shows the pattern there; the bytes of a
 * freed block are not state of the model otherwise). pp_heap_poison fills a buffer.
 *
 * ROM: 0x80095EC0 (52 bytes)
 */
#include "native/types.h"
#include "native/nat_nb.h"

#define HEAP_POISON_WORD 0x7FFF0BADu

void pp_heap_poison(u32 *words, u32 size);
void heap_poison_range(void *bytes, u32 size);

/* Fills the first size / 4 words of a freed block with the poison pattern 0x7FFF0BAD. */
void pp_heap_poison(u32 *words, u32 size)
{
    u32 i;
    for (i = 0; i < (size >> 2); i++)
        words[i] = HEAP_POISON_WORD;
}

/* heap_poison on the freed bytes at `bytes`: the first size / 4 words of the state there take the pattern. */
void heap_poison_range(void *bytes, u32 size)
{
    u32 first = nat_map_n64(bytes);
    u32 i;
    for (i = 0; i < (size >> 2); i++)
        nat_poke_u32(first + 4 * i, HEAP_POISON_WORD);
}
