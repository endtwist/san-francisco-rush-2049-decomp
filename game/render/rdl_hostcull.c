/* gamecore/render/rdl_hostcull.c — game-side culling parameter path for
 * widescreen (docs/065 sec. 7).
 *
 * The game's CPU-side scenery culling is the per-road-stretch mask
 * 0x8009EBC0 (gamecore/track trk_scenery_cull(vp, eye, force_all)); its ROM
 * signature already carries an "enable all scenery" argument. Its only caller
 * is the per-view scene setup func_8009F058 (gamecore/wave2/loop, PASS), which
 * passes 0. The call must go through this wrapper so the host view decides
 * that argument:
 *     rdl_host_scenery_cull_rom(vp, eye, 0)   instead of   trk_scenery_cull(vp, eye, 0)
 * (tools/render/rdl_replay.c installs exactly this as the dispatch target of
 * 0x8009EBC0 and replays func_8009F058; docs/065 sec. 15).
 * With the default host view (aspect 4:3, scenery_force_all 0) this is the
 * ROM call exactly. For a view wider than 4:3 the app sets
 * RdlHostView{ aspect, scenery_force_all = 1 } so scenery the 4:3 stretch mask
 * hides but the wider frustum shows is enabled (the RSP frustum part is
 * RdlParams.clip_x_scale). Kept out of rdl_driver.c so librender.a has no
 * link dependency on gamecore/track except through this file.
 */
#include "rdl.h"
#include "../track/track_render.h"

int rdl_host_scenery_cull(int vp, const float eye[3])
{
    const RdlHostView *v = rdl_host_view();
    int force = (v->aspect > 4.0f / 3.0f + 1e-4f) && v->scenery_force_all;
    return (int)trk_scenery_cull((s32)vp, eye, force);
}

int rdl_host_scenery_cull_rom(int vp, const float eye[3], int rom_force_all)
{
    const RdlHostView *v = rdl_host_view();
    int force = rom_force_all || ((v->aspect > 4.0f / 3.0f + 1e-4f) && v->scenery_force_all);
    return (int)trk_scenery_cull((s32)vp, eye, force);
}
