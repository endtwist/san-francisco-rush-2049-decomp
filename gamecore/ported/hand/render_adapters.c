/* gamecore/ported/hand/render_adapters.c — renderer lane (docs/065 sec. 16)
 * hand ports reached by the live per-frame gfx-task build, registered for
 * pp_call dispatch (auto-discovery, docs/059 sec. 12; origin 'h').
 *
 *   0x8009EBC0  per-road-stretch scenery mask (func_8009F058's only callee
 *               without a port). Hand port: gamecore/track trk_scenery_cull
 *               (track lane, FLAGS-validated, track/STATUS.md). The ROM passes
 *               force_all = 0; a host may widen it for views wider than 4:3
 *               through rdl_scenery_cull_hook (the app points it at librender's
 *               rdl_host_scenery_cull_rom, docs/065 sec. 7). NULL = ROM call.
 *   0x8010761C  race clock HUD element (gamecore/render/rdl_hud.c).
 *   0x800B4360  sprintf wrapper and 0x800BE9E8 text printf (rdl_hud.c vararg
 *               ports). Registered here since docs/073 sec. 5: the gate's
 *               capture harness now passes every o32 word the ROM caller placed
 *               (rt/oracle.c args_from_cpu) and pp_call_* carry PP_MAXARGS
 *               zero-filled PPArgs, so the -x cross-check validates them against
 *               the ROM; they shadow the generated fcvt_wrapper /
 *               music_tempo_adjust (KFAIL VARARGS). rdl_hud_vararg_ports() stays
 *               for the app / tools that install them explicitly (re-adding the
 *               same entry is a no-op).
 *
 * Validation: tools/render/rdl_frame_oracle — the ROM frame build in mipsi vs
 * the production dispatch, whole 8 MB equal (gamecore/render/test.sh step 13).
 * Sources: rdl_hud.c is compiled into this unit; track_render.c/track_mem.c
 * come from render_adapters.mk (HAND_SRCS). */
#include "pp_rt.h"
#include "track/track_render.h"
#include "track/track_mem.h"
#include "../../render/rdl_hud.c"

int (*rdl_scenery_cull_hook)(int vp, const float eye[3], int rom_force_all);

static PPRet hr_scenery_cull(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 eye[3];
    trk_mem_attach(gc_rdram);   /* track lane accessors read the same mirror */
    for (int i = 0; i < 3; i++) eye[i] = pp_ld_f32(a[1].v.i + 4u * (u32)i);
    if (rdl_scenery_cull_hook) r.i = (u32)rdl_scenery_cull_hook((int)a[0].v.i, eye, (int)a[2].v.i);
    else r.i = (u32)trk_scenery_cull((s32)a[0].v.i, eye, (s32)a[2].v.i);
    return r;
}
static PPRet hr_race_clock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)rdl_hud_race_clock(a[0].v.i);
    return r;
}

static const PPPortInfo hri_cull  = { "trk_scenery_cull", 0x8009EBC0u, "iii", 'v', 32, hr_scenery_cull, 'h' };
static const PPPortInfo hri_clock = { "hud_race_clock",   0x8010761Cu, "i",   'i', 32, hr_race_clock,   'h' };
static const PPPortInfo *const pp_hand_render_registry[] = { &hri_cull, &hri_clock, &hri_sprintf, &hri_printf, 0 };

const PPPortInfo *const *hand_render_register(void) { return pp_hand_render_registry; }
