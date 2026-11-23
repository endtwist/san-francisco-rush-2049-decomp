/*
 * nat_snd.h -- the sound node table and the command pool (game/audio/snd_*.c, voice_*.c): 68-byte nodes in a heap block, reached
 * through snd_sources.table (a typed pointer to the first node). A node is a heap record object (heap_800992AC_5440); the objects of
 * the table are made at their addresses, the way the road tables are (gate_node_cross_find.c). Converted units reach a node only
 * through snd_node_slot (the lookup and the command allocator stay static copies in each file, as in the originals).
 */
#ifndef NAT_SND_H
#define NAT_SND_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_bits.h"

typedef heap_800992AC_960 SndPriorityNode;   /* a node of the sound priority tree */

#define SND_NODE_N64_SIZE 68u

/* The node at slot `index` of the table (the slot number is bounded by the handle mask: `index` is a masked handle). */
static inline heap_800992AC_5440 *snd_node_slot(u32 index)
{
    return (heap_800992AC_5440 *)nat_obj_at(NAT_SID_heap_800992AC_5440, nat_map_n64(snd_sources.table) + index * SND_NODE_N64_SIZE);
}

#endif
