/*
 * rdl_hostcull — host-side scenery culling for the display-list interpreter.
 *
 * rdl_host_scenery_cull asks trk_scenery_cull (the native scenery mask of game/track) which scenery to draw, forcing all
 * of it visible when the view is wider than 4:3 and the host view asks for that.
 * The _rom variant also forces it when the caller says the original code does.
 *
 * ROM: none (C helper)
 */
#include "rdl.h"

int trk_scenery_cull(int vp, const float *pos, int force_all);   /* game/track/trk_scenery_cull.c */

int rdl_host_scenery_cull(int vp, const float eye[3])
{
    const RdlHostView *v = rdl_host_view();
    int force = v->aspect > 4.0f / 3.0f + 1e-4f && v->scenery_force_all;
    return trk_scenery_cull(vp, eye, force);
}

int rdl_host_scenery_cull_rom(int vp, const float eye[3], int rom_force_all)
{
    const RdlHostView *v = rdl_host_view();
    int force = rom_force_all || (v->aspect > 4.0f / 3.0f + 1e-4f && v->scenery_force_all);
    return trk_scenery_cull(vp, eye, force);
}
