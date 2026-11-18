/*
 * heap_poison — fills memory with the 0x7FFF0BAD pattern.
 *
 * Writes the word 0x7FFF0BAD to (bytes >> 2) consecutive words from address.
 * heap_free uses it on freed payloads and absorbed block headers.
 *
 * ROM: 0x80095EC0 (52 bytes)
 * Native: a word pointer to the freed block's bytes; the thunk writes the filled words back to the state (nat_buf.h). The block's bytes are not state of the model (nat_heap.h), so the fill only shows through the words the sessions made members.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

void pp_heap_poison(u32 *words, u32 size);

/* Fills the first size / 4 words of a freed block with the poison pattern 0x7FFF0BAD. */
void pp_heap_poison(u32 *words, u32 size)
{
    u32 i;
    for (i = 0; i < (size >> 2); i++)
        words[i] = 0x7FFF0BADu;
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
