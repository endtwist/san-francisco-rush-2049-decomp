/*
 * rf_layer_update -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The argument is the address of one layer record: layer k (20 bytes each) of the three of a slot's sound state (layers[slot], 60 bytes). The native
 * function takes the slot's record and k.
 */
#include "native/nat_thunk.h"

void rf_layer_update(layers_t *layers, s32 k, f32 level, f32 style);

static PPRet dc_thunk_rf_layer_update(const PPArg *a)
{
    PPRet r;
    u32 off = a[0].v.i - nat_map_n64(&layers[0]);

    memset(&r, 0, sizeof r);
    rf_layer_update(&layers[NAT_IDX(off / sizeof(layers_t), 4)], (s32)(off % sizeof(layers_t) / 20u), a[1].v.f, a[2].v.f);
    return r;
}
const PPPortInfo dc_info_rf_layer_update = { "rf_layer_update", 0x800DFB08u, "iff", 'v', 32, dc_thunk_rf_layer_update, 'g' };
