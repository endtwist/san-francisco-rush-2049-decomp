/*
 * rf_layer_update -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original takes the address of one layer of a slot's sound state (a 20-byte record: voice handle, level, style, ...; the three layers of a slot
 * follow each other in layers[slot]) and the level and the style. The native function takes the slot's layers_t and the layer index. The entry finds
 * the element of layers[] that holds the address and the layer within it (the 20-byte stride of layers_t.handle).
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/layout.h"

void rf_layer_update(layers_t *layers, s32 k, f32 level, f32 style);

static PPRet dc_thunk_rf_layer_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const LayoutStruct *st = &layout_structs[SID_layers_t];
    const LayoutMember *handle = NULL;
    u32 w = a[0].v.i, phys = dc_phys_(w);
    layers_t *slot = NULL;
    s32 k = -1;

    for (u32 i = 0; i < st->nmem; i++)
        if (!strcmp(layout_members[st->first + i].name, "handle")) handle = &layout_members[st->first + i];
    if (!handle) pp_fault("dc entry rf_layer_update: layers_t has no handle", 0);
    for (unsigned i = 0; i < layout_nroots && !slot; i++) {
        const LayoutRoot *rt = &layout_roots[i];
        u32 base = dc_phys_(rt->n64_base);

        if (rt->sid != SID_layers_t || phys < base || phys >= base + rt->count * rt->n64_stride) continue;
        slot = (layers_t *)((u8 *)rt->ptr + (size_t)((phys - base) / rt->n64_stride) * rt->native_stride);
        if ((phys - base) % rt->n64_stride % handle->es == handle->n64_off) k = (s32)((phys - base) % rt->n64_stride / handle->es);
    }
    if (!slot || k < 0) pp_fault("dc entry rf_layer_update: the address is no layer of layers[]", w);
    dc_begin();
    rf_layer_update(slot, k, a[1].v.f, a[2].v.f);
    dc_end();
    return r;
}
const PPPortInfo dc_info_rf_layer_update = { "rf_layer_update", 0x800DFB08u, "iff", 'v', 32, dc_thunk_rf_layer_update, 'g' };
