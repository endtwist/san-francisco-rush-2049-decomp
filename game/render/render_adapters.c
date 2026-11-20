/*
 * render_adapters — registers the hand-written render functions for the per-frame graphics-task build.
 *
 * ROM functions reached by the frame build that are replaced here:
 *   0x8009EBC0  per-road-stretch scenery mask (the one callee of the view
 *               renderer without a generated port); calls trk_scenery_cull
 *               from the track code. The ROM passes force_all = 0; a host may
 *               widen it for views wider than 4:3 through
 *               rdl_scenery_cull_hook (the app points it at rdl_host_scenery_cull_rom).
 *               NULL = the ROM behaviour.
 *   0x8010761C  race clock HUD element (rdl_hud.c).
 *   0x800B4360  sprintf wrapper and 0x800BE9E8 text printf (the variadic
 *               ports of rdl_text_sprintf.c and rdl_text_printf.c). They take every argument word the ROM
 *               caller placed, so they can shadow the generated
 *               fcvt_wrapper / music_tempo_adjust entries.
 * rdl_hud.c is compiled into this unit.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include "track/track_render.h"
#include "track/track_mem.h"
#include "rdl_hud.c"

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
extern const PPPortInfo pp_info_text_sprintf, pp_info_text_printf;
static const PPPortInfo *const pp_hand_render_registry[] = { &hri_cull, &hri_clock, &pp_info_text_sprintf, &pp_info_text_printf, 0 };

static const PPPortInfo *const k_vararg_ports[] = { &pp_info_text_sprintf, &pp_info_text_printf, 0 };
const PPPortInfo *const *rdl_hud_vararg_ports(void) { return k_vararg_ports; }

const PPPortInfo *const *hand_render_register(void) { return pp_hand_render_registry; }
