/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A9054
 *   ROM addr : 0x800A9054   size: 568 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A9054.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A9054(u32 s, u32 desc);

/* func_800A9054 @ 0x800A9054: mechanically ported by port.py */
void pp_func_800A9054(u32 s, u32 desc)
{
    {
        u32 tree = (u32)(pp_ld_u32((desc + 0 /*tree_desc_s.dyn_tree*/)));
        s32 max_code = (s32)(pp_ld_s32((desc + 4 /*tree_desc_s.max_code*/)));
        u32 stree = (u32)(pp_ld_u32((pp_ld_u32((desc + 8 /*tree_desc_s.stat_desc*/)) + 0 /*static_tree_desc_s.static_tree*/)));
        u32 extra = (u32)(pp_ld_u32((pp_ld_u32((desc + 8 /*tree_desc_s.stat_desc*/)) + 4 /*static_tree_desc_s.extra_bits*/)));
        s32 base = (s32)(pp_ld_s32((pp_ld_u32((desc + 8 /*tree_desc_s.stat_desc*/)) + 8 /*static_tree_desc_s.extra_base*/)));
        s32 max_length = (s32)(pp_ld_s32((pp_ld_u32((desc + 8 /*tree_desc_s.stat_desc*/)) + 16 /*static_tree_desc_s.max_length*/)));
        s32 h;
        s32 n;
        s32 m;
        s32 bits;
        s32 xbits;
        u16 f;
        s32 overflow = (s32)(0);
        for ((bits = (s32)(0)); (bits <= 15); (bits++))
            pp_st_u16(((s + 2848 /*internal_state.bl_count*/) + (u32)(bits) * 2u), ((u16)(0)));
        pp_st_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(pp_ld_s32((s + 5176 /*internal_state.heap_max*/))) * 4u))) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(0)));
        for ((h = (s32)((pp_ld_s32((s + 5176 /*internal_state.heap_max*/)) + 1))); (h < (((2 * (((256 + 1) + 29))) + 1))); (h++))
            {
                (n = (s32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(h) * 4u))));
                (bits = (s32)((((s32)(pp_ld_u16((((tree + (u32)(pp_ld_u16((((tree + (u32)(n) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.dad*/))) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))) + 1)));
                if ((bits > max_length))
                    ((bits = (s32)(max_length)), (overflow++));
                pp_st_u16((((tree + (u32)(n) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(bits)));
                if ((n > max_code))
                    continue;
                ({ u32 _t1 = ((s + 2848 /*internal_state.bl_count*/) + (u32)(bits) * 2u); u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
                (xbits = (s32)(0));
                if ((n >= base))
                    (xbits = (s32)(pp_ld_s32((extra + (u32)((n - base)) * 4u))));
                (f = (u16)(pp_ld_u16((((tree + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))));
                ({ u32 _t2 = (s + 5772 /*internal_state.opt_len*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) + (u32)((((u32)(f)) * ((u32)(((bits + xbits)))))))); });
                if (stree)
                    ({ u32 _t3 = (s + 5776 /*internal_state.static_len*/); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) + (u32)((((u32)(f)) * ((u32)(((((s32)(pp_ld_u16((((stree + (u32)(n) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))) + xbits)))))))); });
            }
        if ((overflow == 0))
            return;
        ;
        do
            {
                (bits = (s32)((max_length - 1)));
                while ((((s32)(pp_ld_u16(((s + 2848 /*internal_state.bl_count*/) + (u32)(bits) * 2u)))) == 0))
                    (bits--);
                ({ u32 _t4 = ((s + 2848 /*internal_state.bl_count*/) + (u32)(bits) * 2u); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o - 1); pp_st_u16(_t4, _n); _o; });
                ({ u32 _t5 = ((s + 2848 /*internal_state.bl_count*/) + (u32)((bits + 1)) * 2u); pp_st_u16(_t5, (u16)((s32)pp_ld_u16(_t5) + (s32)(2))); });
                ({ u32 _t6 = ((s + 2848 /*internal_state.bl_count*/) + (u32)(max_length) * 2u); u16 _o = pp_ld_u16(_t6); u16 _n = (u16)(_o - 1); pp_st_u16(_t6, _n); _o; });
                (overflow = (s32)((s32)overflow - (s32)(2)));
            }
        while ((overflow > 0));
        for ((bits = (s32)(max_length)); (bits != 0); (bits--))
            {
                (n = (s32)(((s32)(pp_ld_u16(((s + 2848 /*internal_state.bl_count*/) + (u32)(bits) * 2u))))));
                while ((n != 0))
                    {
                        (m = (s32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)((--h)) * 4u))));
                        if ((m > max_code))
                            continue;
                        if ((((u32)(pp_ld_u16((((tree + (u32)(m) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))) != ((u32)(bits))))
                            {
                                ;
                                ({ u32 _t7 = (s + 5772 /*internal_state.opt_len*/); pp_st_u32(_t7, (u32)((u32)pp_ld_u32(_t7) + (u32)(((u32)((((((s32)(bits)) - ((s32)(pp_ld_u16((((tree + (u32)(m) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))))) * ((s32)(pp_ld_u16((((tree + (u32)(m) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))))))))); });
                                pp_st_u16((((tree + (u32)(m) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(bits)));
                            }
                        (n--);
                    }
            }
    }
}

PPRet pp_thunk_func_800A9054(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A9054((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A9054 = { "func_800A9054", 0x800A9054u, "ii", 'v', 32, pp_thunk_func_800A9054, 'g' };
