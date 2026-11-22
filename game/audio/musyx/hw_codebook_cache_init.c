/*
 * hw_codebook_cache_init — MusyX hardware layer: builds the ADPCM codebook
 * cache.
 *
 * Allocates `count` 20-byte nodes and `count` 256-byte buffers (the buffer
 * area is invalidated with osInvalDCache), links the nodes into a doubly
 * linked free list (head 0x80038348, each node pointing at its own buffer)
 * and empties the active list (0x80038344).
 *
 * ROM: 0x80011F60 (604 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_codebook_cache_init(s32 count);

/* the ADPCM codebook cache: `count` 20-byte nodes chained in index order (free list), each owning 256 bytes of one buffer */
void pp_hw_codebook_cache_init(s32 count)
{
    s32 i;
    heap_8010FC80_1920 *nodes;
    MX_CHECK_COUNT(count, audio_buffer_nodes);
    unk_80038338 = nat_map_host(mx_alloc((u32)count * 20u, 0));
    unk_8003833C = mx_alloc((u32)(count * 256), 0);
    osInvalDCache(nat_map_host(unk_8003833C), count * 256);
    active = NULL;
    freel = unk_80038338;
    nodes = (heap_8010FC80_1920 *)unk_80038338;
    nodes[0].unk_8 = unk_8003833C;
    nodes[0].unk_4 = NULL;
    for (i = 1; i < count; i++) {
        nodes[i].unk_4 = &nodes[i - 1];
        nodes[i - 1].next = &nodes[i];
        nodes[i].unk_8 = unk_8003833C + (u32)(i * 256) * 1u;
    }
    nodes[i - 1].next = NULL;
    unk_80038340 = 0;
}

PPRet pp_thunk_hw_codebook_cache_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_codebook_cache_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_codebook_cache_init = { "hw_codebook_cache_init", 0x80011F60u, "i", 'v', 32, pp_thunk_hw_codebook_cache_init, 'g' };
