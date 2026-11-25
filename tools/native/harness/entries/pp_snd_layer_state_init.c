/*
 * pp_snd_layer_state_init -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the layer as a SndLayerRef (references to the five members of the model: handle and four values). The registry argument is the
 * address of the layer's five words: the entry reads them into locals, hands the references to the locals over and writes the locals back.
 */
#include "native/nat_thunk.h"
#include "audio/snd_layer.h"

void pp_snd_layer_state_init(SndLayerRef layer);

static PPRet dc_thunk_pp_snd_layer_state_init(const PPArg *a)
{
    PPRet r;
    u32 at = a[0].v.i;
    s32 handle;
    f32 value[4];
    SndLayerRef layer = { &handle, { &value[0], &value[1], &value[2], &value[3] } };
    int i;

    memset(&r, 0, sizeof r);
    handle = (s32)nt_rd32(at);
    for (i = 0; i < 4; i++)
        value[i] = nt_rdf(at + 4u + 4u * (u32)i);
    pp_snd_layer_state_init(layer);
    nt_wr32(at, (u32)handle);
    for (i = 0; i < 4; i++)
        nt_wrf(at + 4u + 4u * (u32)i, value[i]);
    return r;
}
const PPPortInfo dc_info_pp_snd_layer_state_init = { "snd_layer_state_init", 0x800D54BCu, "i", 'v', 32, dc_thunk_pp_snd_layer_state_init, 'g' };
