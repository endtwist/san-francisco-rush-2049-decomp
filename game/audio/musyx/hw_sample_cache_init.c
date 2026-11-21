/*
 * hw_sample_cache_init — MusyX hardware layer: builds the sample streaming
 * cache.
 *
 * Allocates `count` lines of 0x600 bytes (invalidated with osInvalDCache)
 * and `count` 24-byte nodes, empties the used list (0x80038354 to
 * 0x80038358) and links all nodes into the free list at 0x8003835C, each
 * pointing at its line.
 *
 * ROM: 0x800123A8 (628 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_sample_cache_init(u16 count);

/* the sample cache: `count` 24-byte nodes chained in index order (free list), each owning 1536 bytes of one buffer */
void pp_hw_sample_cache_init(u16 count)
{
    s32 i;
    heap_8010FC80_6144 *nodes;
    MX_CHECK_COUNT(count, audio_cache_nodes);
    unk_8003834C = mx_alloc((u32)(count * 1536), 0);
    rom_osInvalDCache(unk_8003834C, count * 1536);
    unk_80038350 = nat_map_host(mx_alloc(count * 24u, 0));
    tail = NULL;
    head_038358 = NULL;
    unk_8003835C = unk_80038350;
    nodes = (heap_8010FC80_6144 *)unk_80038350;
    nodes[0].prev_node = NULL;
    nodes[0].unk_14 = unk_8003834C;
    for (i = 1; i < count; i++) {
        nodes[i - 1].next_node = &nodes[i];
        nodes[i].prev_node = &nodes[i - 1];
        nodes[i].unk_14 = unk_8003834C + (u32)(i * 1536) * 1u;
    }
    nodes[i - 1].next_node = NULL;
}

PPRet pp_thunk_hw_sample_cache_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_sample_cache_init((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_init = { "hw_sample_cache_init", 0x800123A8u, "i", 'v', 32, pp_thunk_hw_sample_cache_init, 'g' };
