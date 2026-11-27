/*
 * pp_heap_poison -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The function fills a buffer of size / 4 words. The entry gives it a local buffer of that length and writes every word to the state through the
 * address accessors (a window of the touched words would end where the recording ends; a freed block is poisoned in full).
 */
#include "../tools/native/harness/nat_thunk.h"

void pp_heap_poison(u32 *words, u32 size);

static PPRet dc_thunk_pp_heap_poison(const PPArg *a)
{
    PPRet r;
    u32 n = a[1].v.i >> 2, i;
    u32 *words;

    memset(&r, 0, sizeof r);
    if (n > 0x200000u)
        pp_fault("heap_poison: size outside the RAM", a[1].v.i);
    words = (u32 *)calloc(n ? n : 1, 4);
    pp_heap_poison(words, a[1].v.i);
    for (i = 0; i < n; i++)
        nt_wr32(a[0].v.i + 4 * i, words[i]);
    free(words);
    return r;
}
const PPPortInfo dc_info_pp_heap_poison = { "heap_poison", 0x80095EC0u, "ii", 'v', 32, dc_thunk_pp_heap_poison, 'g' };
