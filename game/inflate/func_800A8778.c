/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A8778
 *   ROM addr : 0x800A8778   size: 1556 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A8778.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A8778(u32 s, u32 tree, s32 max_code);

/* func_800A8778 @ 0x800A8778: mechanically ported by port.py */
void pp_func_800A8778(u32 s, u32 tree, s32 max_code)
{
    {
        s32 n;
        s32 prevlen = (s32)((-1));
        s32 curlen;
        s32 nextlen = (s32)(((s32)(pp_ld_u16((((tree + (u32)(0) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
        s32 count = (s32)(0);
        s32 max_count = (s32)(7);
        s32 min_count = (s32)(4);
        if ((nextlen == 0))
            ((max_count = (s32)(138)), (min_count = (s32)(3)));
        for ((n = (s32)(0)); (n <= max_code); (n++))
            {
                (curlen = (s32)(nextlen));
                (nextlen = (s32)(((s32)(pp_ld_u16((((tree + (u32)((n + 1)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/))))));
                if ((((++count) < max_count) && (curlen == nextlen)))
                    {
                        continue;
                    }
                else
                    if ((count < min_count))
                        {
                            do
                                {
                                    {
                                        s32 len = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                            {
                                                s32 val = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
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
                                                ({ u32 _t5 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t5, (u16)((s32)pp_ld_u16(_t5) | (s32)((((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                ({ u32 _t6 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t6, (s32)((s32)pp_ld_s32(_t6) + (s32)(len))); });
                                            }
                                    }
                                    ;
                                }
                            while (((--count) != 0));
                        }
                    else
                        if ((curlen != 0))
                            {
                                if ((curlen != prevlen))
                                    {
                                        {
                                            s32 len = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                                {
                                                    s32 val = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
                                                    ({ u32 _t7 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t7, (u16)((s32)pp_ld_u16(_t7) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                                    {
                                                        {
                                                            pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t8 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t8); s32 _n = (s32)(_o + 1); pp_st_s32(_t8, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                                        }
                                                        ;
                                                        {
                                                            pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t9 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t9); s32 _n = (s32)(_o + 1); pp_st_s32(_t9, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                                        }
                                                        ;
                                                    }
                                                    ;
                                                    pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                                    ({ u32 _t10 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t10, (s32)((u32)pp_ld_s32(_t10) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                                                }
                                            else
                                                {
                                                    ({ u32 _t11 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t11, (u16)((s32)pp_ld_u16(_t11) | (s32)((((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                    ({ u32 _t12 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t12, (s32)((s32)pp_ld_s32(_t12) + (s32)(len))); });
                                                }
                                        }
                                        ;
                                        (count--);
                                    }
                                ;
                                {
                                    s32 len = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(16) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                    if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                        {
                                            s32 val = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(16) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
                                            ({ u32 _t13 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t13, (u16)((s32)pp_ld_u16(_t13) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                            {
                                                {
                                                    pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t14 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t14); s32 _n = (s32)(_o + 1); pp_st_s32(_t14, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                                }
                                                ;
                                                {
                                                    pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t15 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t15); s32 _n = (s32)(_o + 1); pp_st_s32(_t15, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                                }
                                                ;
                                            }
                                            ;
                                            pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                            ({ u32 _t16 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t16, (s32)((u32)pp_ld_s32(_t16) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                                        }
                                    else
                                        {
                                            ({ u32 _t17 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t17, (u16)((s32)pp_ld_u16(_t17) | (s32)((((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(16) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                            ({ u32 _t18 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t18, (s32)((s32)pp_ld_s32(_t18) + (s32)(len))); });
                                        }
                                }
                                ;
                                {
                                    s32 len = (s32)(2);
                                    if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                        {
                                            s32 val = (s32)((count - 3));
                                            ({ u32 _t19 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t19, (u16)((s32)pp_ld_u16(_t19) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                            {
                                                {
                                                    pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t20 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t20); s32 _n = (s32)(_o + 1); pp_st_s32(_t20, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                                }
                                                ;
                                                {
                                                    pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t21 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t21); s32 _n = (s32)(_o + 1); pp_st_s32(_t21, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                                }
                                                ;
                                            }
                                            ;
                                            pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                            ({ u32 _t22 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t22, (s32)((u32)pp_ld_s32(_t22) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                                        }
                                    else
                                        {
                                            ({ u32 _t23 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t23, (u16)((s32)pp_ld_u16(_t23) | (s32)((((count - 3)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                            ({ u32 _t24 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t24, (s32)((s32)pp_ld_s32(_t24) + (s32)(len))); });
                                        }
                                }
                                ;
                            }
                        else
                            if ((count <= 10))
                                {
                                    {
                                        s32 len = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(17) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                            {
                                                s32 val = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(17) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
                                                ({ u32 _t25 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t25, (u16)((s32)pp_ld_u16(_t25) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                                {
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t26 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t26); s32 _n = (s32)(_o + 1); pp_st_s32(_t26, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t27 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t27); s32 _n = (s32)(_o + 1); pp_st_s32(_t27, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                                ({ u32 _t28 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t28, (s32)((u32)pp_ld_s32(_t28) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t29 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t29, (u16)((s32)pp_ld_u16(_t29) | (s32)((((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(17) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                ({ u32 _t30 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t30, (s32)((s32)pp_ld_s32(_t30) + (s32)(len))); });
                                            }
                                    }
                                    ;
                                    {
                                        s32 len = (s32)(3);
                                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                            {
                                                s32 val = (s32)((count - 3));
                                                ({ u32 _t31 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t31, (u16)((s32)pp_ld_u16(_t31) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                                {
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t32 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t32); s32 _n = (s32)(_o + 1); pp_st_s32(_t32, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t33 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t33); s32 _n = (s32)(_o + 1); pp_st_s32(_t33, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                                ({ u32 _t34 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t34, (s32)((u32)pp_ld_s32(_t34) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t35 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t35, (u16)((s32)pp_ld_u16(_t35) | (s32)((((count - 3)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                ({ u32 _t36 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t36, (s32)((s32)pp_ld_s32(_t36) + (s32)(len))); });
                                            }
                                    }
                                    ;
                                }
                            else
                                {
                                    {
                                        s32 len = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(18) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                            {
                                                s32 val = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(18) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
                                                ({ u32 _t37 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t37, (u16)((s32)pp_ld_u16(_t37) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                                {
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t38 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t38); s32 _n = (s32)(_o + 1); pp_st_s32(_t38, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t39 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t39); s32 _n = (s32)(_o + 1); pp_st_s32(_t39, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                                ({ u32 _t40 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t40, (s32)((u32)pp_ld_s32(_t40) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t41 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t41, (u16)((s32)pp_ld_u16(_t41) | (s32)((((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(18) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                ({ u32 _t42 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t42, (s32)((s32)pp_ld_s32(_t42) + (s32)(len))); });
                                            }
                                    }
                                    ;
                                    {
                                        s32 len = (s32)(7);
                                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                            {
                                                s32 val = (s32)((count - 11));
                                                ({ u32 _t43 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t43, (u16)((s32)pp_ld_u16(_t43) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                                {
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t44 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t44); s32 _n = (s32)(_o + 1); pp_st_s32(_t44, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t45 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t45); s32 _n = (s32)(_o + 1); pp_st_s32(_t45, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                                ({ u32 _t46 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t46, (s32)((u32)pp_ld_s32(_t46) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t47 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t47, (u16)((s32)pp_ld_u16(_t47) | (s32)((((count - 11)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                ({ u32 _t48 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t48, (s32)((s32)pp_ld_s32(_t48) + (s32)(len))); });
                                            }
                                    }
                                    ;
                                }
                (count = (s32)(0));
                (prevlen = (s32)(curlen));
                if ((nextlen == 0))
                    {
                        ((max_count = (s32)(138)), (min_count = (s32)(3)));
                    }
                else
                    if ((curlen == nextlen))
                        {
                            ((max_count = (s32)(6)), (min_count = (s32)(3)));
                        }
                    else
                        {
                            ((max_count = (s32)(7)), (min_count = (s32)(4)));
                        }
            }
    }
}

PPRet pp_thunk_func_800A8778(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A8778((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A8778 = { "func_800A8778", 0x800A8778u, "iii", 'v', 32, pp_thunk_func_800A8778, 'g' };
