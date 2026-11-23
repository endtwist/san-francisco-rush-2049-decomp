/*
 * heap_poison — fills memory with the 0x7FFF0BAD pattern.
 *
 * Writes the word 0x7FFF0BAD to (bytes >> 2) consecutive words from address.
 * heap_free uses it on freed payloads and absorbed block headers.
 *
 * ROM: 0x80095EC0 (52 bytes)
 * Native: heap_poison_range is the call of heap_free: it takes the freed bytes as a host pointer and writes the pattern as N64 words
 * of the state (a word that a member holds shows the pattern there; the bytes of a freed block are not state of the model otherwise).
 * pp_heap_poison fills a buffer (the registry thunk of the ROM function fills one and writes it back).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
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

PPRet pp_thunk_heap_poison(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 n = a[1].v.i >> 2, i;
    u32 *words = (u32 *)calloc(n ? n : 1, 4);
    pp_heap_poison(words, a[1].v.i);
    for (i = 0; i < n; i++)
        nb_put_u32(a[0].v.i + 4 * i, words[i]);
    free(words);
    return r;
}
const PPPortInfo pp_info_heap_poison = { "heap_poison", 0x80095EC0u, "ii", 'v', 32, pp_thunk_heap_poison, 'g' };
