/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : trk_poly_mat
 *   ROM addr : 0x800AD650   size: 228 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/race_frame_edge_near/group.c (byte-matched; lock src/blob/groups/race_frame_edge_near/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/trk_poly_mat.c (see docs/058). */
#include "pp_rt.h"

void pp_trk_poly_mat(u32 arg0, u32 arg1);

/* trk_poly_mat @ 0x800AD650: mechanically ported by port.py */
void pp_trk_poly_mat(u32 arg0, u32 arg1)
{
    {
        u32 o = arg1;
        u32 p = arg0;
        pp_st_f32(o + 0 * 4u, (f32)pp_ld_s16(p + 0 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 1 * 4u, (f32)pp_ld_s16(p + 1 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 2 * 4u, (f32)pp_ld_s16(p + 2 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 3 * 4u, (f32)pp_ld_s16(p + 3 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 4 * 4u, (f32)pp_ld_s16(p + 4 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 5 * 4u, (f32)pp_ld_s16(p + 5 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 6 * 4u, (f32)pp_ld_s16(p + 6 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 7 * 4u, (f32)pp_ld_s16(p + 7 * 2u) * 6.1035156e-5f);
        pp_st_f32(o + 8 * 4u, (f32)pp_ld_s16(p + 8 * 2u) * 6.1035156e-5f);
    }
}

PPRet pp_thunk_trk_poly_mat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_trk_poly_mat(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_trk_poly_mat = { "trk_poly_mat", 0x800AD650u, "ii", 'v', 32, pp_thunk_trk_poly_mat, 'g' };
