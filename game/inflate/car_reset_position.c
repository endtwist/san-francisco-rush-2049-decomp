/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_reset_position
 *   ROM addr : 0x800AA454   size: 692 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/inflate/car_reset_position.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_read_buf(u32 strm, u32 buf, u32 size);
void pp_car_reset_position(u32 s);

static /* read_buf @ 0x00000000: mechanically ported by port.py */
s32 pp_read_buf(u32 strm, u32 buf, u32 size)
{
    {
        u32 len = pp_ld_u32(strm + 4 /*z_stream_s.avail_in*/);
        if (len > size)
            len = size;
        if (len == 0)
            return 0;
        pp_st_u32(strm + 4 /*z_stream_s.avail_in*/, pp_ld_u32(strm + 4 /*z_stream_s.avail_in*/) - len);
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(buf), pp_ai(pp_ld_u32(strm + 0 /*z_stream_s.next_in*/)), pp_ai(len));
        pp_st_u32(strm + 0 /*z_stream_s.next_in*/, pp_ld_u32(strm + 0 /*z_stream_s.next_in*/) + len * 1u);
        pp_st_u32(strm + 8 /*z_stream_s.total_in*/, pp_ld_u32(strm + 8 /*z_stream_s.total_in*/) + len);
        return (s32)len;
    }
}

/* car_reset_position @ 0x800AA454: mechanically ported by port.py */
void pp_car_reset_position(u32 s)
{
    {
        u32 n;
        u32 m;
        u32 p;
        u32 more;
        u32 wsize = pp_ld_u32(s + 20 /*internal_state.w_size*/);
        do
            {
                more = pp_ld_u32(s + 36 /*internal_state.window_size*/) - pp_ld_u32(s + 92 /*internal_state.lookahead*/) - pp_ld_u32(s + 84 /*internal_state.strstart*/);
                if (more == 0 && pp_ld_u32(s + 84 /*internal_state.strstart*/) == 0 && pp_ld_u32(s + 92 /*internal_state.lookahead*/) == 0)
                    {
                        more = wsize;
                    }
                else
                    if (more == (u32)-1)
                        {
                            more--;
                        }
                    else
                        if (pp_ld_u32(s + 84 /*internal_state.strstart*/) >= wsize + (pp_ld_u32(s + 20 /*internal_state.w_size*/) - (258 + 3 + 1)))
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(s + 32 /*internal_state.window*/)), pp_ai(pp_ld_u32(s + 32 /*internal_state.window*/) + wsize * 1u), pp_ai(wsize));
                                pp_st_u32(s + 88 /*internal_state.match_start*/, pp_ld_u32(s + 88 /*internal_state.match_start*/) - wsize);
                                pp_st_u32(s + 84 /*internal_state.strstart*/, pp_ld_u32(s + 84 /*internal_state.strstart*/) - wsize);
                                pp_st_s32(s + 68 /*internal_state.block_start*/, pp_ld_s32(s + 68 /*internal_state.block_start*/) - (s32)wsize);
                                n = pp_ld_u32(s + 52 /*internal_state.hash_size*/);
                                p = pp_ld_u32(s + 44 /*internal_state.head*/) + n * 2u;
                                do
                                    {
                                        m = pp_ld_u16(({ u32 _o = p; p -= 2u; p; }));
                                        pp_st_u16(p, (u16)(m >= wsize ? m - wsize : (u32)0));
                                    }
                                while (--n);
                                n = wsize;
                                p = pp_ld_u32(s + 40 /*internal_state.prev*/) + n * 2u;
                                do
                                    {
                                        m = pp_ld_u16(({ u32 _o = p; p -= 2u; p; }));
                                        pp_st_u16(p, (u16)(m >= wsize ? m - wsize : (u32)0));
                                    }
                                while (--n);
                                more = more + wsize;
                            }
                if (pp_ld_u32(pp_ld_u32(s + 0 /*internal_state.strm*/) + 4 /*z_stream_s.avail_in*/) == 0)
                    return;
                ;
                n = (u32)pp_read_buf(pp_ld_u32(s + 0 /*internal_state.strm*/), pp_ld_u32(s + 32 /*internal_state.window*/) + pp_ld_u32(s + 84 /*internal_state.strstart*/) * 1u + pp_ld_u32(s + 92 /*internal_state.lookahead*/) * 1u, more);
                pp_st_u32(s + 92 /*internal_state.lookahead*/, pp_ld_u32(s + 92 /*internal_state.lookahead*/) + n);
                if (pp_ld_u32(s + 92 /*internal_state.lookahead*/) >= 3)
                    {
                        pp_st_u32(s + 48 /*internal_state.ins_h*/, pp_ld_u8(pp_ld_u32(s + 32 /*internal_state.window*/) + pp_ld_u32(s + 84 /*internal_state.strstart*/) * 1u));
                        pp_st_u32(s + 48 /*internal_state.ins_h*/, ((pp_ld_u32(s + 48 /*internal_state.ins_h*/) << (pp_ld_u32(s + 64 /*internal_state.hash_shift*/) & 31)) ^ pp_ld_u8(pp_ld_u32(s + 32 /*internal_state.window*/) + (pp_ld_u32(s + 84 /*internal_state.strstart*/) + 1) * 1u)) & pp_ld_u32(s + 60 /*internal_state.hash_mask*/));
                    }
            }
        while (pp_ld_u32(s + 92 /*internal_state.lookahead*/) < 258 + 3 + 1 && pp_ld_u32(pp_ld_u32(s + 0 /*internal_state.strm*/) + 4 /*z_stream_s.avail_in*/) != 0);
    }
}

PPRet pp_thunk_car_reset_position(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_reset_position(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_reset_position = { "car_reset_position", 0x800AA454u, "i", 'v', 32, pp_thunk_car_reset_position, 'g' };
