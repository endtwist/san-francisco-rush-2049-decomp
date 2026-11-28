/*
 * viewport_setup -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The call builds the viewport's VI mode in a platform record (vi_mode_state.custom) outside the state model: dc_vi_modes.h reads the image's words into it
 * before the call and writes the changed words back after it.
 */
#include "dc_vi_modes.h"

void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);

static PPRet dc_thunk_pp_viewport_setup(const PPArg *a)
{
    PPRet r;
    u32 before[DC_VI_WORDS];

    memset(&r, 0, sizeof r);
    dc_vi_modes_import(before);
    pp_viewport_setup((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    dc_vi_modes_export(before);
    return r;
}
const PPPortInfo dc_info_pp_viewport_setup = { "viewport_setup", 0x80001B44u, "iiii", 'v', 32, dc_thunk_pp_viewport_setup, 'g' };
