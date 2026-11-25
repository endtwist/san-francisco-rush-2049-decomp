/*
 * pp_car_models_quads_create -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The texture banks name loader arrays the state import leaves as tokens; prim_alloc reads the size of the shadow and peer quads' textures
 * (effect_texture_ids[6] and [7]) from them, so their banks are decoded from the case words first (dc_tex_banks.h). The recorded call reads a
 * bank's first word and the texture entries only, not its count: the counts are raised for the decoding and put back, so that nothing of them
 * reaches the state.
 */
#include "native/nat.h"
#include "dc_tex_banks.h"

void pp_car_models_quads_create(void);

static PPRet dc_thunk_pp_car_models_quads_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s32 saved[2];
    s32 bank[2];
    s32 k;

    for (k = 0; k < 2; k++) {
        u16 parameter = effect_texture_ids[6 + k];

        bank[k] = parameter >> 10;
        saved[k] = texture_tabs[bank[k]].count;
        if (saved[k] < (parameter & 1023) + 1)
            texture_tabs[bank[k]].count = (parameter & 1023) + 1;
    }
    dc_texture_banks_prepare();
    for (k = 1; k >= 0; k--)
        texture_tabs[bank[k]].count = saved[k];
    pp_car_models_quads_create();
    return r;
}
const PPPortInfo dc_info_pp_car_models_quads_create = { "car_models_quads_create", 0x800B1B48u, "", 'v', 32, dc_thunk_pp_car_models_quads_create, 'g' };
