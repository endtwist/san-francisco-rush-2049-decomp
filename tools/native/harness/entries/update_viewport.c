/*
 * update_viewport -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The call rebuilds the viewport's VI mode in a platform record (vi_mode_state.custom) outside the state model: dc_vi_modes.h reads the image's words into it
 * before the call and writes the changed words back after it.
 */
#include "dc_vi_modes.h"

void update_viewport(s32 x, s32 y);

static PPRet dc_thunk_update_viewport(const PPArg *a)
{
    PPRet r;
    u32 before[DC_VI_WORDS];

    memset(&r, 0, sizeof r);
    dc_vi_modes_import(before);
    update_viewport((s32)a[0].v.i, (s32)a[1].v.i);
    dc_vi_modes_export(before);
    return r;
}
const PPPortInfo dc_info_update_viewport = { "update_viewport", 0x80001F2Cu, "ii", 'v', 32, dc_thunk_update_viewport, 'g' };
