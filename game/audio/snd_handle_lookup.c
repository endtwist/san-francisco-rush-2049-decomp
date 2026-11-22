/*
 * snd_handle_lookup — maps a sound handle to its node.
 *
 * Sound nodes are 68 bytes each in the table whose address is stored at
 * 0x80110244. The node index is handle & mask (mask at 0x80146104); the handle
 * is valid only if the node's id (+12) still equals it. Returns the node
 * address, or 0 for a stale handle or -1.
 *
 * ROM: 0x80091BA8 (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_snd.h"

heap_800992AC_5440 *pp_snd_handle_lookup(s32 h);

/* The live node of a handle, or NULL for -1 and for a handle whose slot has been reused. */
heap_800992AC_5440 *pp_snd_handle_lookup(s32 h)
{
    heap_800992AC_5440 *node;
    if (h == -1)
        return NULL;
    node = snd_node_slot((u32)(h & snd_handle.index_mask));
    if ((s32)node->tag != h)
        return NULL;
    return node;
}
