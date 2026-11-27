/*
 * snd_handle_lookup — maps a sound handle to its node.
 *
 * The sound nodes are the table snd_sources. The node index is handle & snd_handle.index_mask; the handle is valid only if the node's tag
 * still equals it. Returns the node, or NULL for a stale handle or -1.
 *
 * ROM: 0x80091BA8 (84 bytes)
 */
#include "native/types.h"
#include "native/nat_snd.h"

/* The live node of a handle, or NULL for -1 and for a handle whose slot has been reused. */
SndNode *snd_handle_lookup(s32 h)
{
    SndNode *node;
    if (h == -1)
        return NULL;
    if ((s32)snd_node_slot_tag((u32)(h & snd_handle.index_mask)) != h)
        return NULL;
    node = snd_node_slot((u32)(h & snd_handle.index_mask));
    return node;
}
