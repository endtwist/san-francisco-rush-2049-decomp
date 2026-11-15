/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_collision_init
 *   ROM addr : 0x800A8D9C   size: 412 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_collision_init.c (see docs/058). */
#include "pp_rt.h"

void pp_car_collision_init(u32 s, u32 buf, u32 stored_len, s32 eof);
static void pp_func_800A8174(u32 s);
static void pp_copy_block(u32 s, u32 buf, u32 len, s32 header);

/* car_collision_init @ 0x800A8D9C: mechanically ported by port.py */
void pp_car_collision_init(u32 s, u32 buf, u32 stored_len, s32 eof)
{
    {
        {
            s32 len = (s32)(3);
            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                {
                    s32 val = (s32)((((0 << 1)) + eof));
                    ({ u32 _t1 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                    {
                        {
                            pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t2 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                        }
                        ;
                        {
                            pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t3 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t3); s32 _n = (s32)(_o + 1); pp_st_s32(_t3, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                        }
                        ;
                    }
                    ;
                    pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                    ({ u32 _t4 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                }
            else
                {
                    ({ u32 _t5 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t5, (u16)((s32)pp_ld_u16(_t5) | (s32)((((((0 << 1)) + eof)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                    ({ u32 _t6 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t6, (s32)((s32)pp_ld_s32(_t6) + (s32)(len))); });
                }
        }
        ;
        pp_st_u32((s + 5780 /*internal_state.compressed_len*/), ((((pp_ld_u32((s + 5780 /*internal_state.compressed_len*/)) + ((u32)(3))) + ((u32)(7)))) & ((u32)((~7)))));
        ({ u32 _t7 = (s + 5780 /*internal_state.compressed_len*/); pp_st_u32(_t7, (u32)((u32)pp_ld_u32(_t7) + (u32)((((stored_len + ((u32)(4)))) << 3)))); });
        pp_copy_block(s, buf, ((u32)(stored_len)), 1);
    }
}

PPRet pp_thunk_car_collision_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_collision_init((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_car_collision_init = { "car_collision_init", 0x800A8D9Cu, "iiii", 'v', 32, pp_thunk_car_collision_init, 'g' };

static /* func_800A8174 @ 0x800A8174: mechanically ported by port.py */
void pp_func_800A8174(u32 s)
{
    {
        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > 8))
            {
                {
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t1 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                    }
                    ;
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t2 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                    }
                    ;
                }
                ;
            }
        else
            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > 0))
                {
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t3 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t3); s32 _n = (s32)(_o + 1); pp_st_s32(_t3, _n); _o; })) * 1u), (((u8)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/))))));
                    }
                    ;
                }
        pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)(0)));
        pp_st_s32((s + 5796 /*internal_state.bi_valid*/), 0);
    }
}

static /* copy_block @ 0x00000000: mechanically ported by port.py */
void pp_copy_block(u32 s, u32 buf, u32 len, s32 header)
{
    {
        pp_func_800A8174(s);
        pp_st_s32((s + 5788 /*internal_state.last_eob_len*/), 8);
        if (header)
            {
                {
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t1 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; })) * 1u), (((u8)(((((s32)((((u16)(len))))) & 255))))));
                    }
                    ;
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t2 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)((((u16)(len))))))) >> 8))))));
                    }
                    ;
                }
                ;
                {
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t3 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t3); s32 _n = (s32)(_o + 1); pp_st_s32(_t3, _n); _o; })) * 1u), (((u8)(((((s32)((((u16)((~len)))))) & 255))))));
                    }
                    ;
                    {
                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t4 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t4); s32 _n = (s32)(_o + 1); pp_st_s32(_t4, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)((((u16)((~len)))))))) >> 8))))));
                    }
                    ;
                }
                ;
            }
        while ((len--))
            {
                {
                    pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t5 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t5); s32 _n = (s32)(_o + 1); pp_st_s32(_t5, _n); _o; })) * 1u), ((u8)(pp_ld_u8((buf++)))));
                }
                ;
            }
    }
}
