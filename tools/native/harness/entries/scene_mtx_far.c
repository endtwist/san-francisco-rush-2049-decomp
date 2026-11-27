/*
 * scene_mtx_far -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The object record is four rows of three floats (the rotation and the position as the fourth row), the output a run of 16 words of the image. The
 * entry reads the 12 floats and the 16 words into locals, gives the function those, and writes back the words the function changed through the
 * address accessors, so that the output words hold the numbers the game computed whatever width the model's members have over the matrix buffer.
 */
#include "../tools/native/harness/nat_thunk.h"

void scene_mtx_far(s32 view, const f32 (*obj)[3], u32 *m, f32 scale, s32 absolute);

static PPRet dc_thunk_scene_mtx_far(const PPArg *a)
{
    PPRet r;
    f32 obj[4][3];
    u32 out[16], before[16];
    u32 i;

    memset(&r, 0, sizeof r);
    for (i = 0; i < 12; i++)
        ((f32 *)obj)[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; i < 16; i++)
        before[i] = out[i] = nt_rd32(a[2].v.i + 4 * i);
    scene_mtx_far((s32)a[0].v.i, (const f32 (*)[3])obj, out, a[3].v.f, (s32)a[4].v.i);
    for (i = 0; i < 16; i++)
        if (out[i] != before[i])
            nt_wr32(a[2].v.i + 4 * i, out[i]);
    return r;
}
const PPPortInfo dc_info_scene_mtx_far = { "scene_mtx_far", 0x8009D708u, "iiifi", 'v', 32, dc_thunk_scene_mtx_far, 'g' };
