/* gamecore/wave2/ui/overrides/mode_select_input.c — HAND override (wave-2 ui).
 *   ROM addr : 0x800DFB08   size: 152 bytes
 *   started from: SFRush2049-decomp/cloud/work/frontier/w10g/mode_select_input/best.c : mode_select_input (attempt, port.py slice)
 *   why: attempt misses the osRecvMesg/osJamMesg lock around the style update and calls entity_hierarchy_update instead of entity_transform_calc (IPA a0,f22,f24,f26,f28 with -2.0f x3); IPA params s0,f12,f28
 * Fixed by hand against the ROM disassembly (tools/port2/ui/mipsdis.py mode_select_input);
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

void pp_mode_select_input(u32 state, f32 level, f32 style);

/* mode_select_input @ 0x800DFB08 (IPA: state=s0, level=f12, style=f28), by hand from the ROM:
 *   800DFB10..2C  level != state->level -> state->level = level; client_sync(state->handle, level)
 *   800DFB34..8C  style != state->style -> state->style = style; osRecvMesg(&D_80142728, 0, 1);
 *                 entity_transform_calc(handle, -2, -2, -2, style) [f22,f24,f26,f28]; osJamMesg(&D_80142728, 0, 0) */
void pp_mode_select_input(u32 state, f32 level, f32 style)
{
    if (level != pp_ld_f32(state + 4)) {
        pp_st_f32(state + 4, level);
        pp_call_v(0x80091E5Cu, "if", "client_sync", 2, pp_ai(pp_ld_u32(state + 0)), pp_af(level));
    }
    if (style != pp_ld_f32(state + 8)) {
        u32 handle;
        pp_st_f32(state + 8, style);
        handle = pp_ld_u32(state + 0);            /* loaded in the osRecvMesg delay slot */
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80091CA4u, "iffff", "entity_transform_calc", 5, pp_ai(handle), pp_af(-2.0f), pp_af(-2.0f),
                  pp_af(-2.0f), pp_af(style));
        pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_mode_select_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mode_select_input((u32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f);
    return r;
}
const PPPortInfo pp_info_mode_select_input = { "mode_select_input", 0x800DFB08u, "iff", 'v', 32, pp_thunk_mode_select_input, 'o' };
