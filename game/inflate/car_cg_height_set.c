/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_cg_height_set
 *   ROM addr : 0x800A80D0   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/inflate/car_cg_height_set.c (see docs/058). */
#include "pp_rt.h"

void pp_car_cg_height_set(u32 strm);

/* car_cg_height_set @ 0x800A80D0: mechanically ported by port.py */
void pp_car_cg_height_set(u32 strm)
{
    {
        u32 len = (u32)pp_ld_s32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 12 /*internal_state.pending*/);
        if (len > pp_ld_u32(strm + 16 /*z_stream_s.avail_out*/))
            len = pp_ld_u32(strm + 16 /*z_stream_s.avail_out*/);
        if (len == 0)
            return;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(strm + 12 /*z_stream_s.next_out*/)), pp_ai(pp_ld_u32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 8 /*internal_state.pending_out*/)), pp_ai(len));
        pp_st_u32(strm + 12 /*z_stream_s.next_out*/, pp_ld_u32(strm + 12 /*z_stream_s.next_out*/) + len * 1u);
        ({ u32 _t2 = pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 8 /*internal_state.pending_out*/; pp_st_u32(_t2, pp_ld_u32(_t2) + len * 1u); });
        pp_st_u32(strm + 20 /*z_stream_s.total_out*/, pp_ld_u32(strm + 20 /*z_stream_s.total_out*/) + len);
        pp_st_u32(strm + 16 /*z_stream_s.avail_out*/, pp_ld_u32(strm + 16 /*z_stream_s.avail_out*/) - len);
        ({ u32 _t5 = pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 12 /*internal_state.pending*/; pp_st_s32(_t5, (s32)((u32)pp_ld_s32(_t5) - len)); });
        if (pp_ld_s32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 12 /*internal_state.pending*/) == 0)
            {
                pp_st_u32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 8 /*internal_state.pending_out*/, pp_ld_u32(pp_ld_u32(strm + 24 /*z_stream_s.state*/) + 4 /*internal_state.pending_buf*/));
            }
    }
}

PPRet pp_thunk_car_cg_height_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_cg_height_set(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_cg_height_set = { "car_cg_height_set", 0x800A80D0u, "i", 'v', 32, pp_thunk_car_cg_height_set, 'g' };
