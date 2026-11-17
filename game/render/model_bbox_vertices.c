/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : model_bbox_vertices
 *   ROM addr : 0x800A7E10   size: 704 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A7E10.c (byte-matched; lock src/blob/func_800A7E10.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/model_bbox_vertices.c (see docs/058). */
#include "pp_rt.h"

void pp_model_bbox_vertices(u32 min, u32 max, s16 idx);

/* model_bbox_vertices @ 0x800A7E10: mechanically ported by port.py */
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
