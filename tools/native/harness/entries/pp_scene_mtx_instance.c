/*
 * scene_mtx_instance -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The instance record and the output matrix are runs of words of the image (the caller's frame or a node's object record). The entry reads the 12
 * floats of the record and the 16 words of the matrix into locals, gives the function those, and writes back the words the function changed through
 * the address accessors, so that the output words hold the numbers the game computed whatever width the model's members have over the matrix buffer.
 */
#include "../tools/native/harness/n64_thunk.h"

typedef struct DcSceneInstance { f32 m[9]; f32 pos[3]; } DcSceneInstance;
s32 pp_scene_mtx_instance(s32 idx, const DcSceneInstance *src, GuMtx *out, f32 w, s32 absolute);

static PPRet dc_thunk_pp_scene_mtx_instance(const PPArg *a)
{
    PPRet r;
    DcSceneInstance src;
    GuMtx out;
    u32 before[16];
    u32 i;

    memset(&r, 0, sizeof r);
    for (i = 0; i < 9; i++)
        src.m[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; i < 3; i++)
        src.pos[i] = nt_rdf(a[1].v.i + 36 + 4 * i);
    for (i = 0; i < 16; i++)
        before[i] = out.w[i] = nt_rd32(a[2].v.i + 4 * i);
    r.i = (u32)pp_scene_mtx_instance((s32)a[0].v.i, &src, &out, a[3].v.f, (s32)a[4].v.i);
    for (i = 0; i < 16; i++)
        if (out.w[i] != before[i])
            nt_wr32(a[2].v.i + 4 * i, out.w[i]);
    return r;
}
const PPPortInfo dc_info_pp_scene_mtx_instance = { "scene_mtx_instance", 0x8009D45Cu, "iiifi", 'i', 32, dc_thunk_pp_scene_mtx_instance, 'g' };
