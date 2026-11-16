/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AAB3C
 *   ROM addr : 0x800AAB3C   size: 812 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AAB3C.c (see docs/058). */
#include "pp_rt.h"

static void pp_tr_static_init(void);
void pp_func_800AAB3C(u32 s);
static void pp_func_800A81FC(u32 s);
static void pp_car_collision_update(u32 tree, s32 max_code, u32 bl_count);
static u32 pp_func_800A8F38(u32 code, s32 len);

/* NOTE: static local func_800AAB3C.static_init_done at 0x8011EA10 (data/linkaddrs.txt, verified in retail code) */

static /* tr_static_init @ 0x00000000: mechanically ported by port.py */
void pp_tr_static_init(void)
{
    PP_FRAME(_fp, 40);
    {
        s32 n;
        s32 bits;
        s32 length;
        s32 code;
        s32 dist;
        if (pp_ld_s32(0x8011EA10u))
            return;
        (length = (s32)(0));
        for ((code = (s32)(0)); (code < (29 - 1)); (code++))
            {
                pp_st_s32((0x80152578u + (u32)(code) * 4u), length);
                for ((n = (s32)(0)); (n < ((1 << ((pp_ld_s32((0x8011E888u + (u32)(code) * 4u))) & 31)))); (n++))
                    {
                        pp_st_u8((0x80152468u + (u32)((length++)) * 1u), ((u8)(code)));
                    }
            }
        ;
        pp_st_u8((0x80152468u + (u32)((length - 1)) * 1u), ((u8)(code)));
        (dist = (s32)(0));
        for ((code = (s32)(0)); (code < 16); (code++))
            {
                pp_st_s32((0x80152600u + (u32)(code) * 4u), dist);
                for ((n = (s32)(0)); (n < ((1 << ((pp_ld_s32((0x8011E8FCu + (u32)(code) * 4u))) & 31)))); (n++))
                    {
                        pp_st_u8((0x80152260u + (u32)((dist++)) * 1u), ((u8)(code)));
                    }
            }
        ;
        (dist = (s32)((s32)dist >> (7)));
        for (; (code < 30); (code++))
            {
                pp_st_s32((0x80152600u + (u32)(code) * 4u), (dist << 7));
                for ((n = (s32)(0)); (n < ((1 << ((((pp_ld_s32((0x8011E8FCu + (u32)(code) * 4u)) - 7))) & 31)))); (n++))
                    {
                        pp_st_u8((0x80152260u + (u32)((256 + (dist++))) * 1u), ((u8)(code)));
                    }
            }
        ;
        for ((bits = (s32)(0)); (bits <= 15); (bits++))
            pp_st_u16(((_fp + 8) + (u32)(bits) * 2u), ((u16)(0)));
        (n = (s32)(0));
        while ((n <= 143))
            (pp_st_u16((((0x801249F0u + (u32)((n++)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(8))), ({ u32 _t1 = ((_fp + 8) + (u32)(8) * 2u); u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }));
        while ((n <= 255))
            (pp_st_u16((((0x801249F0u + (u32)((n++)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(9))), ({ u32 _t2 = ((_fp + 8) + (u32)(9) * 2u); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; }));
        while ((n <= 279))
            (pp_st_u16((((0x801249F0u + (u32)((n++)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(7))), ({ u32 _t3 = ((_fp + 8) + (u32)(7) * 2u); u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; }));
        while ((n <= 287))
            (pp_st_u16((((0x801249F0u + (u32)((n++)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(8))), ({ u32 _t4 = ((_fp + 8) + (u32)(8) * 2u); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; }));
        pp_car_collision_update(((u32)(0x801249F0u)), ((((256 + 1) + 29)) + 1), (_fp + 8));
        for ((n = (s32)(0)); (n < 30); (n++))
            {
                pp_st_u16((((0x80124E70u + (u32)(n) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(5)));
                pp_st_u16((((0x80124E70u + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/), ((u16)(pp_func_800A8F38(((u32)(n)), 5))));
            }
        pp_st_s32(0x8011EA10u, 1);
    }
}

/* func_800AAB3C @ 0x800AAB3C: mechanically ported by port.py */
void pp_func_800AAB3C(u32 s)
{
    {
        pp_tr_static_init();
        pp_st_u32((s + 5780 /*internal_state.compressed_len*/), ((u32)(0)));
        pp_st_u32(((s + 2812 /*internal_state.l_desc*/) + 0 /*tree_desc_s.dyn_tree*/), (s + 120 /*internal_state.dyn_ltree*/));
        pp_st_u32(((s + 2812 /*internal_state.l_desc*/) + 8 /*tree_desc_s.stat_desc*/), 0x8011E9D4u);
        pp_st_u32(((s + 2824 /*internal_state.d_desc*/) + 0 /*tree_desc_s.dyn_tree*/), (s + 2412 /*internal_state.dyn_dtree*/));
        pp_st_u32(((s + 2824 /*internal_state.d_desc*/) + 8 /*tree_desc_s.stat_desc*/), 0x8011E9E8u);
        pp_st_u32(((s + 2836 /*internal_state.bl_desc*/) + 0 /*tree_desc_s.dyn_tree*/), (s + 2656 /*internal_state.bl_tree*/));
        pp_st_u32(((s + 2836 /*internal_state.bl_desc*/) + 8 /*tree_desc_s.stat_desc*/), 0x8011E9FCu);
        pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)(0)));
        pp_st_s32((s + 5796 /*internal_state.bi_valid*/), 0);
        pp_st_s32((s + 5788 /*internal_state.last_eob_len*/), 8);
        pp_func_800A81FC(s);
    }
}

PPRet pp_thunk_func_800AAB3C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AAB3C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AAB3C = { "func_800AAB3C", 0x800AAB3Cu, "i", 'v', 32, pp_thunk_func_800AAB3C, 'g' };

static /* func_800A81FC @ 0x800A81FC: mechanically ported by port.py */
void pp_func_800A81FC(u32 s)
{
    {
        s32 n;
        for ((n = (s32)(0)); (n < (((256 + 1) + 29))); (n++))
            pp_st_u16(((((s + 120 /*internal_state.dyn_ltree*/) + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(0)));
        for ((n = (s32)(0)); (n < 30); (n++))
            pp_st_u16(((((s + 2412 /*internal_state.dyn_dtree*/) + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(0)));
        for ((n = (s32)(0)); (n < 19); (n++))
            pp_st_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(0)));
        pp_st_u16(((((s + 120 /*internal_state.dyn_ltree*/) + (u32)(256) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(1)));
        pp_st_u32((s + 5772 /*internal_state.opt_len*/), pp_st_u32((s + 5776 /*internal_state.static_len*/), ((u32)(0))));
        pp_st_u32((s + 5764 /*internal_state.last_lit*/), pp_st_u32((s + 5784 /*internal_state.matches*/), ((u32)(0))));
    }
}

static /* car_collision_update @ 0x800A8F64: mechanically ported by port.py */
void pp_car_collision_update(u32 tree, s32 max_code, u32 bl_count)
{
    PP_FRAME(_fp, 32);
    {
        u16 code = (u16)(((u16)(0)));
        s32 bits;
        s32 n;
        for ((bits = (s32)(1)); (bits <= 15); (bits++))
            {
                pp_st_u16(((_fp + 0) + (u32)(bits) * 2u), (code = (u16)(((u16)((((((s32)(code)) + ((s32)(pp_ld_u16((bl_count + (u32)((bits - 1)) * 2u)))))) << 1))))));
            }
        ;
        ;
        for ((n = (s32)(0)); (n <= max_code); (n++))
            {
                s32 len = (s32)(((s32)(pp_ld_u16((((tree + (u32)(n) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
                if ((len == 0))
                    continue;
                pp_st_u16((((tree + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.code*/), ((u16)(pp_func_800A8F38(((u32)(({ u32 _t1 = ((_fp + 0) + (u32)(len) * 2u); u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }))), len))));
                ;
            }
    }
}

static /* func_800A8F38 @ 0x800A8F38: mechanically ported by port.py */
u32 pp_func_800A8F38(u32 code, s32 len)
{
    {
        u32 res = (u32)(((u32)(0)));
        do
            {
                (res = (u32)((u32)res | (u32)((code & ((u32)(1))))));
                ((code = (u32)((u32)code >> (1))), (res = (u32)((u32)res << (1))));
            }
        while (((--len) > 0));
        return (res >> 1);
    }
}
