/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A8284
 *   ROM addr : 0x800A8284   size: 1268 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A8284.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A8284(u32 s, u32 ltree, u32 dtree);

/* func_800A8284 @ 0x800A8284: mechanically ported by port.py */
void pp_func_800A8284(u32 s, u32 ltree, u32 dtree)
{
    {
        u32 dist;
        s32 lc;
        u32 lx = (u32)(((u32)(0)));
        u32 code;
        s32 extra;
        if ((pp_ld_u32((s + 5764 /*internal_state.last_lit*/)) != ((u32)(0))))
            do
                {
                    (dist = (u32)(((u32)(pp_ld_u16((pp_ld_u32((s + 5768 /*internal_state.d_buf*/)) + (u32)(lx) * 2u))))));
                    (lc = (s32)(((s32)(pp_ld_u8((pp_ld_u32((s + 5756 /*internal_state.l_buf*/)) + (u32)((lx++)) * 1u))))));
                    if ((dist == ((u32)(0))))
                        {
                            {
                                s32 len = (s32)(((s32)(pp_ld_u16((((ltree + (u32)(lc) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                    {
                                        s32 val = (s32)(((s32)(pp_ld_u16((((ltree + (u32)(lc) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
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
                                        ({ u32 _t5 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t5, (u16)((s32)pp_ld_u16(_t5) | (s32)((((s32)(pp_ld_u16((((ltree + (u32)(lc) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                        ({ u32 _t6 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t6, (s32)((s32)pp_ld_s32(_t6) + (s32)(len))); });
                                    }
                            }
                            ;
                            ;
                        }
                    else
                        {
                            (code = (u32)(((u32)(pp_ld_u8((0x80152468u + (u32)(lc) * 1u))))));
                            {
                                s32 len = (s32)(((s32)(pp_ld_u16((((ltree + (u32)(((code + ((u32)(256))) + ((u32)(1)))) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                    {
                                        s32 val = (s32)(((s32)(pp_ld_u16((((ltree + (u32)(((code + ((u32)(256))) + ((u32)(1)))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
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
                                        ({ u32 _t11 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t11, (u16)((s32)pp_ld_u16(_t11) | (s32)((((s32)(pp_ld_u16((((ltree + (u32)(((code + ((u32)(256))) + ((u32)(1)))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                        ({ u32 _t12 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t12, (s32)((s32)pp_ld_s32(_t12) + (s32)(len))); });
                                    }
                            }
                            ;
                            (extra = (s32)(pp_ld_s32((0x8011E888u + (u32)(code) * 4u))));
                            if ((extra != 0))
                                {
                                    (lc = (s32)((s32)lc - (s32)(pp_ld_s32((0x80152578u + (u32)(code) * 4u)))));
                                    {
                                        s32 len = (s32)(extra);
                                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                            {
                                                s32 val = (s32)(lc);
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
                                                ({ u32 _t17 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t17, (u16)((s32)pp_ld_u16(_t17) | (s32)((lc << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                ({ u32 _t18 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t18, (s32)((s32)pp_ld_s32(_t18) + (s32)(len))); });
                                            }
                                    }
                                    ;
                                }
                            (dist--);
                            (code = (u32)(((u32)((((dist < ((u32)(256))) ? ((s32)(pp_ld_u8((0x80152260u + (u32)(dist) * 1u)))) : ((s32)(pp_ld_u8((0x80152260u + (u32)((((u32)(256)) + ((dist >> 7)))) * 1u))))))))));
                            ;
                            {
                                s32 len = (s32)(((s32)(pp_ld_u16((((dtree + (u32)(code) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                                if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                    {
                                        s32 val = (s32)(((s32)(pp_ld_u16((((dtree + (u32)(code) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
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
                                        ({ u32 _t23 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t23, (u16)((s32)pp_ld_u16(_t23) | (s32)((((s32)(pp_ld_u16((((dtree + (u32)(code) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                        ({ u32 _t24 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t24, (s32)((s32)pp_ld_s32(_t24) + (s32)(len))); });
                                    }
                            }
                            ;
                            (extra = (s32)(pp_ld_s32((0x8011E8FCu + (u32)(code) * 4u))));
                            if ((extra != 0))
                                {
                                    (dist = (u32)((u32)dist - (u32)(((u32)(pp_ld_s32((0x80152600u + (u32)(code) * 4u)))))));
                                    {
                                        s32 len = (s32)(extra);
                                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                                            {
                                                s32 val = (s32)(((s32)(dist)));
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
                                                ({ u32 _t29 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t29, (u16)((u32)pp_ld_u16(_t29) | (u32)((dist << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                                ({ u32 _t30 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t30, (s32)((s32)pp_ld_s32(_t30) + (s32)(len))); });
                                            }
                                    }
                                    ;
                                }
                        }
                    ;
                }
            while ((lx < pp_ld_u32((s + 5764 /*internal_state.last_lit*/))));
        {
            s32 len = (s32)(((s32)(pp_ld_u16((((ltree + (u32)(256) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                {
                    s32 val = (s32)(((s32)(pp_ld_u16((((ltree + (u32)(256) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))));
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
                    ({ u32 _t35 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t35, (u16)((s32)pp_ld_u16(_t35) | (s32)((((s32)(pp_ld_u16((((ltree + (u32)(256) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                    ({ u32 _t36 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t36, (s32)((s32)pp_ld_s32(_t36) + (s32)(len))); });
                }
        }
        ;
        pp_st_s32((s + 5788 /*internal_state.last_eob_len*/), ((s32)(pp_ld_u16((((ltree + (u32)(256) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
    }
}

PPRet pp_thunk_func_800A8284(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A8284((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A8284 = { "func_800A8284", 0x800A8284u, "iii", 'v', 32, pp_thunk_func_800A8284, 'g' };
