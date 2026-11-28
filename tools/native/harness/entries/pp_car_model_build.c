/*
 * pp_car_model_build -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The body texture is a record of a texture bank (effect_texture_ids[9]); the bank names a loader array the state import leaves as a token, and a pointer
 * to one of its records the function stores in the scene node has to map back to the address of the directory entry. The bank is decoded from the case
 * words first (dc_tex_banks.h). The recorded call reads the bank's first word only, not its count: the count is raised for the decoding and put back,
 * so that nothing of it reaches the state.
 */
#include "native/layout.h"
#include "dc_tex_banks.h"

void pp_car_model_build(s16 index, s16 palette, s32 mode);

static PPRet dc_thunk_pp_car_model_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u16 parameter = effect_texture_ids[9];
    s32 bank = parameter >> 10;
    s32 count = texture_tabs[bank].count;

    if (count < (parameter & 1023) + 1)
        texture_tabs[bank].count = (parameter & 1023) + 1;
    dc_texture_banks_prepare();
    texture_tabs[bank].count = count;
    pp_car_model_build((s16)a[0].v.i, (s16)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo dc_info_pp_car_model_build = { "car_model_build", 0x800B15B4u, "iii", 'v', 32, dc_thunk_pp_car_model_build, 'g' };
