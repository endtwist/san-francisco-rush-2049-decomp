/*
 * model_bbox_vertices — writes a bounding box as eight vertices.
 *
 * Appends the eight corners of the box from `min` to `max` (float triples) to
 * the vertex pool at 0x80157248 starting at slot 0x80156CE0, each coordinate
 * multiplied by 16 and stored as an s16. ORs ((slot << 3) | 7) into the second
 * flag word of scene node `idx`, advances the slot counter by 8 and raises the
 * high-water mark 0x80156D30.
 *
 * ROM: 0x800A7E10 (704 bytes)
 */
#include "pp_rt.h"

void pp_model_bbox_vertices(u32 min, u32 max, s16 idx);

void pp_model_bbox_vertices(u32 min, u32 max, s16 idx)
{
    {
        u32 vtx;
        vtx = 0x80157248u + (u32)pp_ld_s32(0x80156CE0u) * 16u;
        pp_st_u32(0x8012E700u + (u32)idx * 68u + 4 /*.flags*/, pp_ld_u32(0x8012E700u + (u32)idx * 68u + 4 /*.flags*/) | (u32)((pp_ld_s32(0x80156CE0u) << 3) | 7));
        pp_st_s32(0x80156CE0u, pp_ld_s32(0x80156CE0u) + 8);
        if (pp_ld_s32(0x80156D30u) < pp_ld_s32(0x80156CE0u))
            {
                pp_st_s32(0x80156D30u, pp_ld_s32(0x80156CE0u));
            }
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(min + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(min + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(min + 2 * 4u) * 16.0f));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(min + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(min + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(max + 2 * 4u) * 16.0f));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(min + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(max + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(min + 2 * 4u) * 16.0f));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(min + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(max + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(max + 2 * 4u) * 16.0f));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(max + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(min + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(min + 2 * 4u) * 16.0f));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(max + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(min + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(max + 2 * 4u) * 16.0f));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(max + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(max + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(min + 2 * 4u) * 16.0f));
        ({ u32 _o = vtx; vtx += 16u; _o; });
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 0 * 2u, pp_f2i_s16(pp_ld_f32(max + 0 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 1 * 2u, pp_f2i_s16(pp_ld_f32(max + 1 * 4u) * 16.0f));
        pp_st_s16(vtx + 0 /*.v*/ + 0 /*.ob*/ + 2 * 2u, pp_f2i_s16(pp_ld_f32(max + 2 * 4u) * 16.0f));
    }
}

PPRet pp_thunk_model_bbox_vertices(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_model_bbox_vertices(a[0].v.i, a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_model_bbox_vertices = { "model_bbox_vertices", 0x800A7E10u, "iii", 'v', 32, pp_thunk_model_bbox_vertices, 'g' };
