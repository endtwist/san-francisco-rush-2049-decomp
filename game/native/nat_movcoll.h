/*
 * nat_movcoll.h -- the moving-collision body table. movcoll_bodies points at one heap block of 64-byte MovBody entries (13 of them,
 * movcoll_body_count counts the live ones); each entry is a native object made at its N64 address.
 */
#ifndef NAT_MOVCOLL_H
#define NAT_MOVCOLL_H
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

static inline MovBody *movcoll_body(s32 i)
{
    return (MovBody *)nat_obj_at(NAT_SID_MovBody, nat_map_n64(movcoll_bodies) + (u32)NAT_IDX(i, 13) * 64u);
}
#endif
