/*
 * data_layer_compare — bsearch comparator for the 12-byte layer table
 * entries.
 *
 * Returns the difference of the u16 ids at offset 4 of the two entries.
 *
 * ROM: 0x80016F58 (40 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/nat_idx.h"

/* the part of a layer record the sort compares: the key at +4 */
typedef struct LayerKey {
    u32 head;
    u16 key;
} LayerKey;

s32 pp_data_layer_compare(const LayerKey *left, const LayerKey *right);

/* data_layer_compare @ 0x80016F58: orders layer records by key */
s32 pp_data_layer_compare(const LayerKey *left, const LayerKey *right)
{
    return left->key - right->key;
}

static void layer_key_in(LayerKey *k, u32 n64)
{
    u8 b[6];
    nat_bytes_in(b, n64, sizeof b);
    k->head = ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | b[3];
    k->key = (u16)(((u32)b[4] << 8) | b[5]);
}

PPRet pp_thunk_data_layer_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    LayerKey left, right;
    layer_key_in(&left, a[0].v.i);
    layer_key_in(&right, a[1].v.i);
    r.i = (u32)pp_data_layer_compare(&left, &right);
    return r;
}
const PPPortInfo pp_info_data_layer_compare = { "data_layer_compare", 0x80016F58u, "ii", 'i', 32, pp_thunk_data_layer_compare, 'g' };
