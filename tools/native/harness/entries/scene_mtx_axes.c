/*
 * scene_mtx_axes -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the axes, the position and the output matrix as arrays. The entry reads the axes and the position into locals, gives the
 * function a local copy of the 16 output words and writes back the words the function changed through the address accessors, so that the output words
 * hold the numbers the game computed whatever width the model's members have over the matrix buffer.
 */
#include "../tools/native/harness/nat_thunk.h"

s32 scene_mtx_axes(s32 view, const f32 (*axes)[4], const f32 *pos, u32 *out, f32 w, s32 absolute);

static PPRet dc_thunk_scene_mtx_axes(const PPArg *a)
{
    PPRet r;
    f32 axes[4][4], pos[3];
    u32 out[16], before[16];
    u32 i;

    memset(&r, 0, sizeof r);
    for (i = 0; i < 16; i++)
        ((f32 *)axes)[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; i < 3; i++)
        pos[i] = nt_rdf(a[2].v.i + 4 * i);
    for (i = 0; i < 16; i++)
        before[i] = out[i] = nt_rd32(a[3].v.i + 4 * i);
    r.i = (u32)scene_mtx_axes((s32)a[0].v.i, (const f32 (*)[4])axes, pos, out, a[4].v.f, (s32)a[5].v.i);
    for (i = 0; i < 16; i++)
        if (out[i] != before[i])
            nt_wr32(a[3].v.i + 4 * i, out[i]);
    return r;
}
const PPPortInfo dc_info_scene_mtx_axes = { "scene_mtx_axes", 0x8009D99Cu, "iiiifi", 'i', 32, dc_thunk_scene_mtx_axes, 'g' };
