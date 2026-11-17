/*
 * scene_node_orient_place — orients a scene node along a direction and places it.
 *
 * Sets up the transform of scene node `idx` from a direction and a position.
 * Writes the direction (x, y, z) into the position slot (+36) of the node's
 * transform record, has 0x8008B4C4 turn it into the record's 3x3 orientation,
 * then overwrites the position slot with (nx, ny, nz).
 *
 * ROM: 0x8008B640 (92 bytes)
 */
#include "pp_rt.h"

static u32 pp_model_mat(s16 idx);
void pp_scene_node_orient_place(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz);

/* model_mat: the transform record pointer of a scene node (inlined, no ROM function of its own). */
static
u32 pp_model_mat(s16 idx)
{
    {
        return pp_ld_u32(0x8012E708u + (u32)idx * 68u + 0 /*.m*/);
    }
}

void pp_scene_node_orient_place(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz)
{
    {
        u32 v;
        v = pp_model_mat((s16)idx);
        pp_st_f32(v + 9 * 4u, x);
        pp_st_f32(v + 10 * 4u, y);
        pp_st_f32(v + 11 * 4u, z);
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(v + 9 * 4u), pp_ai(v));
        pp_st_f32(v + 9 * 4u, nx);
        pp_st_f32(v + 10 * 4u, ny);
        pp_st_f32(v + 11 * 4u, nz);
    }
}

PPRet pp_thunk_scene_node_orient_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_orient_place((s32)a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_scene_node_orient_place = { "scene_node_orient_place", 0x8008B640u, "iffffff", 'v', 32, pp_thunk_scene_node_orient_place, 'g' };
