/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_spawn_at_checkpoint
 *   ROM addr : 0x800AA708   size: 1068 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_spawn_at_checkpoint.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800A81FC(u32 s);
static void pp_func_800A928C(u32 s, u32 tree, s32 k);
static void pp_func_800A9054(u32 s, u32 desc);
static void pp_car_collision_update(u32 tree, s32 max_code, u32 bl_count);
static void pp_car_crash_detect(u32 s, u32 desc);
static void pp_func_800A9710(u32 s, u32 tree, s32 max_code);
static void pp_func_800A8778(u32 s, u32 tree, s32 max_code);
static s32 pp_build_bl_tree(u32 s);
static void pp_send_all_trees(u32 s, s32 lcodes, s32 dcodes, s32 blcodes);
static void pp_car_collision_init(u32 s, u32 buf, u32 stored_len, s32 eof);
static u32 pp_car_crash_response(u32 s, u32 buf, u32 stored_len, s32 eof);
static s32 pp_func_800AA028(u32 s, u32 dist, u32 lc);
static void pp_func_800A8284(u32 s, u32 ltree, u32 dtree);
static u32 pp_func_800A8F38(u32 code, s32 len);
static void pp_func_800A8174(u32 s);
static void pp_copy_block(u32 s, u32 buf, u32 len, s32 header);
static void pp_car_cg_height_set(u32 strm);
static s32 pp_read_buf(u32 strm, u32 buf, u32 size);
static u32 pp_func_800AA224(u32 s, u16 cur_match);
static void pp_car_reset_position(u32 s);
s32 pp_car_spawn_at_checkpoint(u32 s);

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

static /* func_800A928C @ 0x800A928C: mechanically ported by port.py */
void pp_func_800A928C(u32 s, u32 tree, s32 k)
{
    {
        s32 v = (s32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(k) * 4u)));
        s32 j = (s32)((k << 1));
        while ((j <= pp_ld_s32((s + 5172 /*internal_state.heap_len*/))))
            {
                if (((j < pp_ld_s32((s + 5172 /*internal_state.heap_len*/))) && (((((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)((j + 1)) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) < ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) || (((((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)((j + 1)) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) == ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) && (((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)((j + 1)) * 4u))) * 1u)))) <= ((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 1u)))))))))))
                    {
                        (j++);
                    }
                if ((((((s32)(pp_ld_u16((((tree + (u32)(v) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) < ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) || (((((s32)(pp_ld_u16((((tree + (u32)(v) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) == ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) && (((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(v) * 1u)))) <= ((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 1u))))))))))
                    break;
                pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(k) * 4u), pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u)));
                (k = (s32)(j));
                (j = (s32)((s32)j << (1)));
            }
        pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(k) * 4u), v);
    }
}

static /* func_800A9054 @ 0x800A9054: mechanically ported by port.py */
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

static /* car_crash_detect @ 0x800A9390: mechanically ported by port.py */
void pp_car_crash_detect(u32 s, u32 desc)
{
    {
        u32 tree = (u32)(pp_ld_u32((desc + 0 /*tree_desc_s.dyn_tree*/)));
        u32 stree = (u32)(pp_ld_u32((pp_ld_u32((desc + 8 /*tree_desc_s.stat_desc*/)) + 0 /*static_tree_desc_s.static_tree*/)));
        s32 elems = (s32)(pp_ld_s32((pp_ld_u32((desc + 8 /*tree_desc_s.stat_desc*/)) + 12 /*static_tree_desc_s.elems*/)));
        s32 n;
        s32 m;
        s32 max_code = (s32)((-1));
        s32 node;
        (pp_st_s32((s + 5172 /*internal_state.heap_len*/), 0), pp_st_s32((s + 5176 /*internal_state.heap_max*/), (((2 * (((256 + 1) + 29))) + 1))));
        for ((n = (s32)(0)); (n < elems); (n++))
            {
                if ((((s32)(pp_ld_u16((((tree + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) != 0))
                    {
                        pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(({ u32 _t1 = (s + 5172 /*internal_state.heap_len*/); s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _n; })) * 4u), (max_code = (s32)(n)));
                        pp_st_u8(((s + 5180 /*internal_state.depth*/) + (u32)(n) * 1u), ((u8)(0)));
                    }
                else
                    {
                        pp_st_u16((((tree + (u32)(n) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(0)));
                    }
            }
        while ((pp_ld_s32((s + 5172 /*internal_state.heap_len*/)) < 2))
            {
                (node = (s32)(pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(({ u32 _t2 = (s + 5172 /*internal_state.heap_len*/); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _n; })) * 4u), (((max_code < 2) ? (++max_code) : 0)))));
                pp_st_u16((((tree + (u32)(node) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)(1)));
                pp_st_u8(((s + 5180 /*internal_state.depth*/) + (u32)(node) * 1u), ((u8)(0)));
                ({ u32 _t3 = (s + 5772 /*internal_state.opt_len*/); u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o - 1); pp_st_u32(_t3, _n); _o; });
                if (stree)
                    ({ u32 _t4 = (s + 5776 /*internal_state.static_len*/); pp_st_u32(_t4, (u32)((u32)pp_ld_u32(_t4) - (u32)(((u32)(pp_ld_u16((((stree + (u32)(node) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/))))))); });
            }
        pp_st_s32((desc + 4 /*tree_desc_s.max_code*/), max_code);
        for ((n = (s32)(pp_div_s32(pp_ld_s32((s + 5172 /*internal_state.heap_len*/)), 2))); (n >= 1); (n--))
            pp_func_800A928C(s, tree, n);
        (node = (s32)(elems));
        do
            {
                {
                    (n = (s32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(1) * 4u))));
                    pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(1) * 4u), pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(({ u32 _t5 = (s + 5172 /*internal_state.heap_len*/); s32 _o = pp_ld_s32(_t5); s32 _n = (s32)(_o - 1); pp_st_s32(_t5, _n); _o; })) * 4u)));
                    pp_func_800A928C(s, tree, 1);
                }
                ;
                (m = (s32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(1) * 4u))));
                pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(({ u32 _t6 = (s + 5176 /*internal_state.heap_max*/); s32 _o = pp_ld_s32(_t6); s32 _n = (s32)(_o - 1); pp_st_s32(_t6, _n); _n; })) * 4u), n);
                pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(({ u32 _t7 = (s + 5176 /*internal_state.heap_max*/); s32 _o = pp_ld_s32(_t7); s32 _n = (s32)(_o - 1); pp_st_s32(_t7, _n); _n; })) * 4u), m);
                pp_st_u16((((tree + (u32)(node) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/), ((u16)((((s32)(pp_ld_u16((((tree + (u32)(n) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) + ((s32)(pp_ld_u16((((tree + (u32)(m) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))))));
                pp_st_u8(((s + 5180 /*internal_state.depth*/) + (u32)(node) * 1u), ((u8)((((((((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(n) * 1u)))) >= ((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(m) * 1u))))) ? ((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(n) * 1u)))) : ((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(m) * 1u)))))) + 1)))));
                pp_st_u16((((tree + (u32)(n) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.dad*/), pp_st_u16((((tree + (u32)(m) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.dad*/), ((u16)(node))));
                pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(1) * 4u), (node++));
                pp_func_800A928C(s, tree, 1);
            }
        while ((pp_ld_s32((s + 5172 /*internal_state.heap_len*/)) >= 2));
        pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(({ u32 _t8 = (s + 5176 /*internal_state.heap_max*/); s32 _o = pp_ld_s32(_t8); s32 _n = (s32)(_o - 1); pp_st_s32(_t8, _n); _n; })) * 4u), pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(1) * 4u)));
        pp_func_800A9054(s, ((u32)(desc)));
        pp_car_collision_update(((u32)(tree)), max_code, (s + 2848 /*internal_state.bl_count*/));
    }
}

static /* func_800A9710 @ 0x800A9710: mechanically ported by port.py */
void pp_func_800A9710(u32 s, u32 tree, s32 max_code)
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
        pp_st_u16((((tree + (u32)((max_code + 1)) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/), ((u16)(65535)));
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
                            ({ u32 _t1 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) + (s32)(count))); });
                        }
                    else
                        if ((curlen != 0))
                            {
                                if ((curlen != prevlen))
                                    ({ u32 _t2 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(curlen) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
                                ({ u32 _t3 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(16) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                            }
                        else
                            if ((count <= 10))
                                {
                                    ({ u32 _t4 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(17) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                                }
                            else
                                {
                                    ({ u32 _t5 = ((((s + 2656 /*internal_state.bl_tree*/) + (u32)(18) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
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

static /* func_800A8778 @ 0x800A8778: mechanically ported by port.py */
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

static /* build_bl_tree @ 0x00000000: mechanically ported by port.py */
s32 pp_build_bl_tree(u32 s)
{
    {
        s32 max_blindex;
        pp_func_800A9710(s, ((u32)((s + 120 /*internal_state.dyn_ltree*/))), pp_ld_s32(((s + 2812 /*internal_state.l_desc*/) + 4 /*tree_desc_s.max_code*/)));
        pp_func_800A9710(s, ((u32)((s + 2412 /*internal_state.dyn_dtree*/))), pp_ld_s32(((s + 2824 /*internal_state.d_desc*/) + 4 /*tree_desc_s.max_code*/)));
        pp_car_crash_detect(s, ((u32)(((s + 2836 /*internal_state.bl_desc*/)))));
        for ((max_blindex = (s32)((19 - 1))); (max_blindex >= 3); (max_blindex--))
            {
                if ((((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(pp_ld_u8((0x8011E9C0u + (u32)(max_blindex) * 1u))) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))) != 0))
                    break;
            }
        ({ u32 _t1 = (s + 5772 /*internal_state.opt_len*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) + (u32)(((u32)(((((3 * ((max_blindex + 1))) + 5) + 5) + 4)))))); });
        ;
        return max_blindex;
    }
}

static /* send_all_trees @ 0x00000000: mechanically ported by port.py */
void pp_send_all_trees(u32 s, s32 lcodes, s32 dcodes, s32 blcodes)
{
    {
        s32 rank;
        ;
        ;
        ;
        {
            s32 len = (s32)(5);
            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                {
                    s32 val = (s32)((lcodes - 257));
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
                    ({ u32 _t5 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t5, (u16)((s32)pp_ld_u16(_t5) | (s32)((((lcodes - 257)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                    ({ u32 _t6 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t6, (s32)((s32)pp_ld_s32(_t6) + (s32)(len))); });
                }
        }
        ;
        {
            s32 len = (s32)(5);
            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                {
                    s32 val = (s32)((dcodes - 1));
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
                    ({ u32 _t11 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t11, (u16)((s32)pp_ld_u16(_t11) | (s32)((((dcodes - 1)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                    ({ u32 _t12 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t12, (s32)((s32)pp_ld_s32(_t12) + (s32)(len))); });
                }
        }
        ;
        {
            s32 len = (s32)(4);
            if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                {
                    s32 val = (s32)((blcodes - 4));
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
                    ({ u32 _t17 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t17, (u16)((s32)pp_ld_u16(_t17) | (s32)((((blcodes - 4)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                    ({ u32 _t18 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t18, (s32)((s32)pp_ld_s32(_t18) + (s32)(len))); });
                }
        }
        ;
        for ((rank = (s32)(0)); (rank < blcodes); (rank++))
            {
                ;
                {
                    s32 len = (s32)(3);
                    if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                        {
                            s32 val = (s32)(((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(pp_ld_u8((0x8011E9C0u + (u32)(rank) * 1u))) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))));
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
                            ({ u32 _t23 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t23, (u16)((s32)pp_ld_u16(_t23) | (s32)((((s32)(pp_ld_u16(((((s + 2656 /*internal_state.bl_tree*/) + (u32)(pp_ld_u8((0x8011E9C0u + (u32)(rank) * 1u))) * 4u) + 2 /*ct_data_s.dl*/) + 0 /*.len*/)))) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                            ({ u32 _t24 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t24, (s32)((s32)pp_ld_s32(_t24) + (s32)(len))); });
                        }
                }
                ;
            }
        ;
        pp_func_800A8778(s, ((u32)((s + 120 /*internal_state.dyn_ltree*/))), (lcodes - 1));
        ;
        pp_func_800A8778(s, ((u32)((s + 2412 /*internal_state.dyn_dtree*/))), (dcodes - 1));
        ;
    }
}

static /* car_collision_init @ 0x800A8D9C: mechanically ported by port.py */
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

static /* car_crash_response @ 0x800A99C8: mechanically ported by port.py */
u32 pp_car_crash_response(u32 s, u32 buf, u32 stored_len, s32 eof)
{
    {
        u32 opt_lenb;
        u32 static_lenb;
        s32 max_blindex = (s32)(0);
        if ((pp_ld_s32((s + 108 /*internal_state.level*/)) > 0))
            {
                pp_car_crash_detect(s, ((u32)(((s + 2812 /*internal_state.l_desc*/)))));
                ;
                pp_car_crash_detect(s, ((u32)(((s + 2824 /*internal_state.d_desc*/)))));
                ;
                (max_blindex = (s32)(pp_build_bl_tree(s)));
                (opt_lenb = (u32)(((((pp_ld_u32((s + 5772 /*internal_state.opt_len*/)) + ((u32)(3))) + ((u32)(7)))) >> 3)));
                (static_lenb = (u32)(((((pp_ld_u32((s + 5776 /*internal_state.static_len*/)) + ((u32)(3))) + ((u32)(7)))) >> 3)));
                ;
                if ((static_lenb <= opt_lenb))
                    (opt_lenb = (u32)(static_lenb));
            }
        else
            {
                ;
                (opt_lenb = (u32)((static_lenb = (u32)((stored_len + ((u32)(5)))))));
            }
        if ((((stored_len + ((u32)(4))) <= opt_lenb) && (buf != ((u32)(0)))))
            {
                pp_car_collision_init(s, buf, stored_len, eof);
            }
        else
            if ((static_lenb == opt_lenb))
                {
                    {
                        s32 len = (s32)(3);
                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                            {
                                s32 val = (s32)((((1 << 1)) + eof));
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
                                ({ u32 _t5 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t5, (u16)((s32)pp_ld_u16(_t5) | (s32)((((((1 << 1)) + eof)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                ({ u32 _t6 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t6, (s32)((s32)pp_ld_s32(_t6) + (s32)(len))); });
                            }
                    }
                    ;
                    pp_func_800A8284(s, ((u32)(0x801249F0u)), ((u32)(0x80124E70u)));
                    ({ u32 _t7 = (s + 5780 /*internal_state.compressed_len*/); pp_st_u32(_t7, (u32)((u32)pp_ld_u32(_t7) + (u32)((((u32)(3)) + pp_ld_u32((s + 5776 /*internal_state.static_len*/)))))); });
                }
            else
                {
                    {
                        s32 len = (s32)(3);
                        if ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/)) > (((s32)(((((u32)((8 * 2))) * 1u)))) - len)))
                            {
                                s32 val = (s32)((((2 << 1)) + eof));
                                ({ u32 _t8 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t8, (u16)((s32)pp_ld_u16(_t8) | (s32)(((val << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31)))))); });
                                {
                                    {
                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t9 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t9); s32 _n = (s32)(_o + 1); pp_st_s32(_t9, _n); _o; })) * 1u), (((u8)(((((s32)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))) & 255))))));
                                    }
                                    ;
                                    {
                                        pp_st_u8((pp_ld_u32((s + 4 /*internal_state.pending_buf*/)) + (u32)(({ u32 _t10 = (s + 12 /*internal_state.pending*/); s32 _o = pp_ld_s32(_t10); s32 _n = (s32)(_o + 1); pp_st_s32(_t10, _n); _o; })) * 1u), (((u8)(((((s32)(((u16)(pp_ld_u16((s + 5792 /*internal_state.bi_buf*/)))))) >> 8))))));
                                    }
                                    ;
                                }
                                ;
                                pp_st_u16((s + 5792 /*internal_state.bi_buf*/), ((u16)((((s32)(((u16)(val)))) >> ((((((((u32)((8 * 2))) * 1u)) - ((u32)(pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))))))) & 31)))));
                                ({ u32 _t11 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t11, (s32)((u32)pp_ld_s32(_t11) + (u32)((((u32)(len)) - ((((u32)((8 * 2))) * 1u)))))); });
                            }
                        else
                            {
                                ({ u32 _t12 = (s + 5792 /*internal_state.bi_buf*/); pp_st_u16(_t12, (u16)((s32)pp_ld_u16(_t12) | (s32)((((((2 << 1)) + eof)) << ((pp_ld_s32((s + 5796 /*internal_state.bi_valid*/))) & 31))))); });
                                ({ u32 _t13 = (s + 5796 /*internal_state.bi_valid*/); pp_st_s32(_t13, (s32)((s32)pp_ld_s32(_t13) + (s32)(len))); });
                            }
                    }
                    ;
                    pp_send_all_trees(s, (pp_ld_s32(((s + 2812 /*internal_state.l_desc*/) + 4 /*tree_desc_s.max_code*/)) + 1), (pp_ld_s32(((s + 2824 /*internal_state.d_desc*/) + 4 /*tree_desc_s.max_code*/)) + 1), (max_blindex + 1));
                    pp_func_800A8284(s, ((u32)((s + 120 /*internal_state.dyn_ltree*/))), ((u32)((s + 2412 /*internal_state.dyn_dtree*/))));
                    ({ u32 _t14 = (s + 5780 /*internal_state.compressed_len*/); pp_st_u32(_t14, (u32)((u32)pp_ld_u32(_t14) + (u32)((((u32)(3)) + pp_ld_u32((s + 5772 /*internal_state.opt_len*/)))))); });
                }
        ;
        pp_func_800A81FC(s);
        if (eof)
            {
                pp_func_800A8174(s);
                ({ u32 _t15 = (s + 5780 /*internal_state.compressed_len*/); pp_st_u32(_t15, (u32)((u32)pp_ld_u32(_t15) + (u32)(((u32)(7))))); });
            }
        ;
        return (pp_ld_u32((s + 5780 /*internal_state.compressed_len*/)) >> 3);
    }
}

static /* func_800AA028 @ 0x800AA028: mechanically ported by port.py */
s32 pp_func_800AA028(u32 s, u32 dist, u32 lc)
{
    {
        pp_st_u16((pp_ld_u32((s + 5768 /*internal_state.d_buf*/)) + (u32)(pp_ld_u32((s + 5764 /*internal_state.last_lit*/))) * 2u), ((u16)(dist)));
        pp_st_u8((pp_ld_u32((s + 5756 /*internal_state.l_buf*/)) + (u32)(({ u32 _t1 = (s + 5764 /*internal_state.last_lit*/); u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 1); pp_st_u32(_t1, _n); _o; })) * 1u), ((u8)(lc)));
        if ((dist == ((u32)(0))))
            {
                ({ u32 _t2 = ((((s + 120 /*internal_state.dyn_ltree*/) + (u32)(lc) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
            }
        else
            {
                ({ u32 _t3 = (s + 5784 /*internal_state.matches*/); u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 1); pp_st_u32(_t3, _n); _o; });
                (dist--);
                ;
                ({ u32 _t4 = ((((s + 120 /*internal_state.dyn_ltree*/) + (u32)(((((s32)(pp_ld_u8((0x80152468u + (u32)(lc) * 1u)))) + 256) + 1)) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                ({ u32 _t5 = ((((s + 2412 /*internal_state.dyn_dtree*/) + (u32)((((dist < ((u32)(256))) ? ((s32)(pp_ld_u8((0x80152260u + (u32)(dist) * 1u)))) : ((s32)(pp_ld_u8((0x80152260u + (u32)((((u32)(256)) + ((dist >> 7)))) * 1u))))))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/); u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
            }
        if (((pp_ld_s32((s + 108 /*internal_state.level*/)) > 2) && (((pp_ld_u32((s + 5764 /*internal_state.last_lit*/)) & ((u32)(4095)))) == ((u32)(0)))))
            {
                u32 out_length = (u32)((((u32)(pp_ld_u32((s + 5764 /*internal_state.last_lit*/)))) * ((u32)(8))));
                u32 in_length = (u32)(((u32)(((((s32)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))) - pp_ld_s32((s + 68 /*internal_state.block_start*/)))))));
                s32 dcode;
                for ((dcode = (s32)(0)); (dcode < 30); (dcode++))
                    {
                        (out_length = (u32)((u32)out_length + (u32)((((u32)(pp_ld_u16(((((s + 2412 /*internal_state.dyn_dtree*/) + (u32)(dcode) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) * ((u32)(((5 + ((s32)(pp_ld_s32((0x8011E8FCu + (u32)(dcode) * 4u))))))))))));
                    }
                (out_length = (u32)((u32)out_length >> (3)));
                ;
                if (((pp_ld_u32((s + 5784 /*internal_state.matches*/)) < pp_div_u32(pp_ld_u32((s + 5764 /*internal_state.last_lit*/)), ((u32)(2)))) && (out_length < pp_div_u32(in_length, ((u32)(2))))))
                    return 1;
            }
        return ((pp_ld_u32((s + 5764 /*internal_state.last_lit*/)) == (pp_ld_u32((s + 5760 /*internal_state.lit_bufsize*/)) - ((u32)(1)))));
    }
}

static /* func_800A8284 @ 0x800A8284: mechanically ported by port.py */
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

static /* car_cg_height_set @ 0x800A80D0: mechanically ported by port.py */
void pp_car_cg_height_set(u32 strm)
{
    {
        u32 len = (u32)(((u32)(pp_ld_s32((pp_ld_u32((strm + 24 /*z_stream_s.state*/)) + 12 /*internal_state.pending*/)))));
        if ((len > pp_ld_u32((strm + 16 /*z_stream_s.avail_out*/))))
            (len = (u32)(pp_ld_u32((strm + 16 /*z_stream_s.avail_out*/))));
        if ((len == ((u32)(0))))
            return;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(pp_ld_u32((strm + 12 /*z_stream_s.next_out*/)))))), pp_ai((u32)(((u32)(pp_ld_u32((pp_ld_u32((strm + 24 /*z_stream_s.state*/)) + 8 /*internal_state.pending_out*/)))))), pp_ai((u32)(len)));
        ({ u32 _t1 = (strm + 12 /*z_stream_s.next_out*/); pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)(len) * 1u); });
        ({ u32 _t2 = (pp_ld_u32((strm + 24 /*z_stream_s.state*/)) + 8 /*internal_state.pending_out*/); pp_st_u32(_t2, pp_ld_u32(_t2) + (u32)(len) * 1u); });
        ({ u32 _t3 = (strm + 20 /*z_stream_s.total_out*/); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) + (u32)(((u32)(len))))); });
        ({ u32 _t4 = (strm + 16 /*z_stream_s.avail_out*/); pp_st_u32(_t4, (u32)((u32)pp_ld_u32(_t4) - (u32)(len))); });
        ({ u32 _t5 = (pp_ld_u32((strm + 24 /*z_stream_s.state*/)) + 12 /*internal_state.pending*/); pp_st_s32(_t5, (s32)((u32)pp_ld_s32(_t5) - (u32)(len))); });
        if ((pp_ld_s32((pp_ld_u32((strm + 24 /*z_stream_s.state*/)) + 12 /*internal_state.pending*/)) == 0))
            {
                pp_st_u32((pp_ld_u32((strm + 24 /*z_stream_s.state*/)) + 8 /*internal_state.pending_out*/), pp_ld_u32((pp_ld_u32((strm + 24 /*z_stream_s.state*/)) + 4 /*internal_state.pending_buf*/)));
            }
    }
}

static /* read_buf @ 0x00000000: mechanically ported by port.py */
s32 pp_read_buf(u32 strm, u32 buf, u32 size)
{
    {
        u32 len = (u32)(pp_ld_u32((strm + 4 /*z_stream_s.avail_in*/)));
        if ((len > size))
            (len = (u32)(size));
        if ((len == ((u32)(0))))
            return 0;
        ({ u32 _t1 = (strm + 4 /*z_stream_s.avail_in*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) - (u32)(len))); });
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(buf)))), pp_ai((u32)(((u32)(pp_ld_u32((strm + 0 /*z_stream_s.next_in*/)))))), pp_ai((u32)(len)));
        ({ u32 _t2 = (strm + 0 /*z_stream_s.next_in*/); pp_st_u32(_t2, pp_ld_u32(_t2) + (u32)(len) * 1u); });
        ({ u32 _t3 = (strm + 8 /*z_stream_s.total_in*/); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) + (u32)(((u32)(len))))); });
        return ((s32)(len));
    }
}

static /* func_800AA224 @ 0x800AA224: mechanically ported by port.py */
u32 pp_func_800AA224(u32 s, u16 cur_match)
{
    {
        u32 chain_length = (u32)(pp_ld_u32((s + 100 /*internal_state.max_chain_length*/)));
        u32 scan = (u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))) + (u32)(pp_ld_u32((s + 84 /*internal_state.strstart*/))) * 1u));
        u32 match;
        s32 len;
        s32 best_len = (s32)(((s32)(pp_ld_u32((s + 96 /*internal_state.prev_length*/)))));
        s32 nice_match = (s32)(pp_ld_s32((s + 116 /*internal_state.nice_match*/)));
        u16 limit = (u16)(((u16)(((pp_ld_u32((s + 84 /*internal_state.strstart*/)) > ((u32)(((u16)(((pp_ld_u32((s + 20 /*internal_state.w_size*/)) - ((u32)((((258 + 3) + 1))))))))))) ? (pp_ld_u32((s + 84 /*internal_state.strstart*/)) - ((u32)(((u16)(((pp_ld_u32((s + 20 /*internal_state.w_size*/)) - ((u32)((((258 + 3) + 1))))))))))) : ((u32)(0))))));
        u32 prev = (u32)(pp_ld_u32((s + 40 /*internal_state.prev*/)));
        u32 wmask = (u32)(pp_ld_u32((s + 28 /*internal_state.w_mask*/)));
        u32 strend = (u32)(((u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))) + (u32)(pp_ld_u32((s + 84 /*internal_state.strstart*/))) * 1u)) + (u32)(258) * 1u));
        u8 scan_end1 = (u8)(pp_ld_u8((scan + (u32)((best_len - 1)) * 1u)));
        u8 scan_end = (u8)(pp_ld_u8((scan + (u32)(best_len) * 1u)));
        ;
        if ((pp_ld_u32((s + 96 /*internal_state.prev_length*/)) >= pp_ld_u32((s + 112 /*internal_state.good_match*/))))
            {
                (chain_length = (u32)((u32)chain_length >> (2)));
            }
        if ((((u32)(nice_match)) > pp_ld_u32((s + 92 /*internal_state.lookahead*/))))
            (nice_match = (s32)(((s32)(pp_ld_u32((s + 92 /*internal_state.lookahead*/))))));
        ;
        do
            {
                ;
                (match = (u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))) + (u32)(((s32)(cur_match))) * 1u)));
                if (((((((s32)(pp_ld_u8((match + (u32)(best_len) * 1u)))) != ((s32)(scan_end))) || (((s32)(pp_ld_u8((match + (u32)((best_len - 1)) * 1u)))) != ((s32)(scan_end1)))) || (((s32)(pp_ld_u8(match))) != ((s32)(pp_ld_u8(scan))))) || (((s32)(pp_ld_u8((++match)))) != ((s32)(pp_ld_u8((scan + (u32)(1) * 1u)))))))
                    continue;
                ((scan += (u32)(2) * 1u), (match++));
                ;
                do
                    {
                    }
                while ((((((((((((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (scan < strend)));
                ;
                (len = (s32)((258 - ((s32)((((s32)((u32)(strend) - (u32)(scan)) / 1)))))));
                (scan = (u32)(((u32)(strend) - (u32)(258) * 1u)));
                if ((len > best_len))
                    {
                        pp_st_u32((s + 88 /*internal_state.match_start*/), ((u32)(cur_match)));
                        (best_len = (s32)(len));
                        if ((len >= nice_match))
                            break;
                        (scan_end1 = (u8)(pp_ld_u8((scan + (u32)((best_len - 1)) * 1u))));
                        (scan_end = (u8)(pp_ld_u8((scan + (u32)(best_len) * 1u))));
                    }
            }
        while (((((s32)(((cur_match = (u16)(pp_ld_u16((prev + (u32)((((u32)(cur_match)) & wmask)) * 2u))))))) > ((s32)(limit))) && ((--chain_length) != ((u32)(0)))));
        if ((((u32)(best_len)) <= pp_ld_u32((s + 92 /*internal_state.lookahead*/))))
            return ((u32)(best_len));
        return pp_ld_u32((s + 92 /*internal_state.lookahead*/));
    }
}

static /* car_reset_position @ 0x800AA454: mechanically ported by port.py */
void pp_car_reset_position(u32 s)
{
    {
        u32 n;
        u32 m;
        u32 p;
        u32 more;
        u32 wsize = (u32)(pp_ld_u32((s + 20 /*internal_state.w_size*/)));
        do
            {
                (more = (u32)(((u32)((((pp_ld_u32((s + 36 /*internal_state.window_size*/)) - ((u32)(pp_ld_u32((s + 92 /*internal_state.lookahead*/))))) - ((u32)(pp_ld_u32((s + 84 /*internal_state.strstart*/))))))))));
                if ((((more == ((u32)(0))) && (pp_ld_u32((s + 84 /*internal_state.strstart*/)) == ((u32)(0)))) && (pp_ld_u32((s + 92 /*internal_state.lookahead*/)) == ((u32)(0)))))
                    {
                        (more = (u32)(wsize));
                    }
                else
                    if ((more == ((u32)(((-1))))))
                        {
                            (more--);
                        }
                    else
                        if ((pp_ld_u32((s + 84 /*internal_state.strstart*/)) >= (wsize + ((pp_ld_u32((s + 20 /*internal_state.w_size*/)) - ((u32)((((258 + 3) + 1)))))))))
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/)))))))), pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))))) + (u32)(wsize) * 1u))))), pp_ai((u32)(((u32)(wsize)))));
                                ({ u32 _t1 = (s + 88 /*internal_state.match_start*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) - (u32)(wsize))); });
                                ({ u32 _t2 = (s + 84 /*internal_state.strstart*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) - (u32)(wsize))); });
                                ({ u32 _t3 = (s + 68 /*internal_state.block_start*/); pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) - (s32)(((s32)(wsize))))); });
                                (n = (u32)(pp_ld_u32((s + 52 /*internal_state.hash_size*/))));
                                (p = (u32)((pp_ld_u32((s + 44 /*internal_state.head*/)) + (u32)(n) * 2u)));
                                do
                                    {
                                        (m = (u32)(((u32)(pp_ld_u16(({ u32 _o = p; p -= 2u; p; }))))));
                                        pp_st_u16(p, ((u16)((((m >= wsize) ? (m - wsize) : ((u32)(0)))))));
                                    }
                                while ((--n));
                                (n = (u32)(wsize));
                                (p = (u32)((pp_ld_u32((s + 40 /*internal_state.prev*/)) + (u32)(n) * 2u)));
                                do
                                    {
                                        (m = (u32)(((u32)(pp_ld_u16(({ u32 _o = p; p -= 2u; p; }))))));
                                        pp_st_u16(p, ((u16)((((m >= wsize) ? (m - wsize) : ((u32)(0)))))));
                                    }
                                while ((--n));
                                (more = (u32)((u32)more + (u32)(wsize)));
                            }
                if ((pp_ld_u32((pp_ld_u32((s + 0 /*internal_state.strm*/)) + 4 /*z_stream_s.avail_in*/)) == ((u32)(0))))
                    return;
                ;
                (n = (u32)(((u32)(pp_read_buf(pp_ld_u32((s + 0 /*internal_state.strm*/)), ((u32)(((u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))))) + (u32)(pp_ld_u32((s + 84 /*internal_state.strstart*/))) * 1u)) + (u32)(pp_ld_u32((s + 92 /*internal_state.lookahead*/))) * 1u), more)))));
                ({ u32 _t4 = (s + 92 /*internal_state.lookahead*/); pp_st_u32(_t4, (u32)((u32)pp_ld_u32(_t4) + (u32)(n))); });
                if ((pp_ld_u32((s + 92 /*internal_state.lookahead*/)) >= ((u32)(3))))
                    {
                        pp_st_u32((s + 48 /*internal_state.ins_h*/), ((u32)(pp_ld_u8((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)(pp_ld_u32((s + 84 /*internal_state.strstart*/))) * 1u)))));
                        (pp_st_u32((s + 48 /*internal_state.ins_h*/), (((((pp_ld_u32((s + 48 /*internal_state.ins_h*/)) << ((pp_ld_u32((s + 64 /*internal_state.hash_shift*/))) & 31))) ^ ((u32)(pp_ld_u8((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)((pp_ld_u32((s + 84 /*internal_state.strstart*/)) + ((u32)(1)))) * 1u)))))) & pp_ld_u32((s + 60 /*internal_state.hash_mask*/)))));
                    }
            }
        while (((pp_ld_u32((s + 92 /*internal_state.lookahead*/)) < ((u32)((((258 + 3) + 1))))) && (pp_ld_u32((pp_ld_u32((s + 0 /*internal_state.strm*/)) + 4 /*z_stream_s.avail_in*/)) != ((u32)(0)))));
    }
}

/* car_spawn_at_checkpoint @ 0x800AA708: mechanically ported by port.py */
s32 pp_car_spawn_at_checkpoint(u32 s)
{
    {
        u16 hash_head = (u16)(((u16)(0)));
        s32 bflush;
        for (; ; )
            {
                if ((pp_ld_u32((s + 92 /*internal_state.lookahead*/)) < ((u32)((((258 + 3) + 1))))))
                    {
                        pp_car_reset_position(s);
                        if ((pp_ld_u32((s + 92 /*internal_state.lookahead*/)) == ((u32)(0))))
                            break;
                    }
                if ((pp_ld_u32((s + 92 /*internal_state.lookahead*/)) >= ((u32)(3))))
                    {
                        ((((pp_st_u32((s + 48 /*internal_state.ins_h*/), (((((pp_ld_u32((s + 48 /*internal_state.ins_h*/)) << ((pp_ld_u32((s + 64 /*internal_state.hash_shift*/))) & 31))) ^ ((u32)(pp_ld_u8((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)((pp_ld_u32((s + 84 /*internal_state.strstart*/)) + ((u32)(((3 - 1)))))) * 1u)))))) & pp_ld_u32((s + 60 /*internal_state.hash_mask*/))))), pp_st_u16((pp_ld_u32((s + 40 /*internal_state.prev*/)) + (u32)((pp_ld_u32((s + 84 /*internal_state.strstart*/)) & pp_ld_u32((s + 28 /*internal_state.w_mask*/)))) * 2u), (hash_head = (u16)(pp_ld_u16((pp_ld_u32((s + 44 /*internal_state.head*/)) + (u32)(pp_ld_u32((s + 48 /*internal_state.ins_h*/))) * 2u)))))), pp_st_u16((pp_ld_u32((s + 44 /*internal_state.head*/)) + (u32)(pp_ld_u32((s + 48 /*internal_state.ins_h*/))) * 2u), ((u16)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))))));
                    }
                (pp_st_u32((s + 96 /*internal_state.prev_length*/), pp_ld_u32((s + 72 /*internal_state.match_length*/))), pp_st_u16((s + 76 /*internal_state.prev_match*/), ((u16)(pp_ld_u32((s + 88 /*internal_state.match_start*/))))));
                pp_st_u32((s + 72 /*internal_state.match_length*/), ((u32)((3 - 1))));
                if ((((((s32)(hash_head)) != 0) && (pp_ld_u32((s + 96 /*internal_state.prev_length*/)) < pp_ld_u32((s + 104 /*internal_state.max_lazy_match*/)))) && ((pp_ld_u32((s + 84 /*internal_state.strstart*/)) - ((u32)(hash_head))) <= ((pp_ld_u32((s + 20 /*internal_state.w_size*/)) - ((u32)((((258 + 3) + 1)))))))))
                    {
                        pp_st_u32((s + 72 /*internal_state.match_length*/), pp_func_800AA224(s, hash_head));
                        if (((pp_ld_u32((s + 72 /*internal_state.match_length*/)) <= ((u32)(5))) && (((pp_ld_u32((s + 72 /*internal_state.match_length*/)) == ((u32)(3))) && ((pp_ld_u32((s + 84 /*internal_state.strstart*/)) - pp_ld_u32((s + 88 /*internal_state.match_start*/))) > ((u32)(4096)))))))
                            {
                                pp_st_u32((s + 72 /*internal_state.match_length*/), ((u32)((3 - 1))));
                            }
                    }
                if (((pp_ld_u32((s + 96 /*internal_state.prev_length*/)) >= ((u32)(3))) && (pp_ld_u32((s + 72 /*internal_state.match_length*/)) <= pp_ld_u32((s + 96 /*internal_state.prev_length*/)))))
                    {
                        u32 max_insert = (u32)(((pp_ld_u32((s + 84 /*internal_state.strstart*/)) + pp_ld_u32((s + 92 /*internal_state.lookahead*/))) - ((u32)(3))));
                        ;
                        (bflush = (s32)(pp_func_800AA028(s, ((pp_ld_u32((s + 84 /*internal_state.strstart*/)) - ((u32)(1))) - ((u32)(pp_ld_u16((s + 76 /*internal_state.prev_match*/))))), (pp_ld_u32((s + 96 /*internal_state.prev_length*/)) - ((u32)(3))))));
                        ({ u32 _t1 = (s + 92 /*internal_state.lookahead*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) - (u32)((pp_ld_u32((s + 96 /*internal_state.prev_length*/)) - ((u32)(1)))))); });
                        ({ u32 _t2 = (s + 96 /*internal_state.prev_length*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) - (u32)(((u32)(2))))); });
                        do
                            {
                                if ((({ u32 _t3 = (s + 84 /*internal_state.strstart*/); u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 1); pp_st_u32(_t3, _n); _n; }) <= max_insert))
                                    {
                                        ((((pp_st_u32((s + 48 /*internal_state.ins_h*/), (((((pp_ld_u32((s + 48 /*internal_state.ins_h*/)) << ((pp_ld_u32((s + 64 /*internal_state.hash_shift*/))) & 31))) ^ ((u32)(pp_ld_u8((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)((pp_ld_u32((s + 84 /*internal_state.strstart*/)) + ((u32)(((3 - 1)))))) * 1u)))))) & pp_ld_u32((s + 60 /*internal_state.hash_mask*/))))), pp_st_u16((pp_ld_u32((s + 40 /*internal_state.prev*/)) + (u32)((pp_ld_u32((s + 84 /*internal_state.strstart*/)) & pp_ld_u32((s + 28 /*internal_state.w_mask*/)))) * 2u), (hash_head = (u16)(pp_ld_u16((pp_ld_u32((s + 44 /*internal_state.head*/)) + (u32)(pp_ld_u32((s + 48 /*internal_state.ins_h*/))) * 2u)))))), pp_st_u16((pp_ld_u32((s + 44 /*internal_state.head*/)) + (u32)(pp_ld_u32((s + 48 /*internal_state.ins_h*/))) * 2u), ((u16)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))))));
                                    }
                            }
                        while ((({ u32 _t4 = (s + 96 /*internal_state.prev_length*/); u32 _o = pp_ld_u32(_t4); u32 _n = (u32)(_o - 1); pp_st_u32(_t4, _n); _n; }) != ((u32)(0))));
                        pp_st_s32((s + 80 /*internal_state.match_available*/), 0);
                        pp_st_u32((s + 72 /*internal_state.match_length*/), ((u32)((3 - 1))));
                        ({ u32 _t5 = (s + 84 /*internal_state.strstart*/); u32 _o = pp_ld_u32(_t5); u32 _n = (u32)(_o + 1); pp_st_u32(_t5, _n); _o; });
                        if (bflush)
                            {
                                {
                                    pp_car_crash_response(s, (((pp_ld_s32((s + 68 /*internal_state.block_start*/)) >= 0) ? ((u32)((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)(((u32)(pp_ld_s32((s + 68 /*internal_state.block_start*/))))) * 1u))) : ((u32)(0)))), ((u32)(((((s32)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))) - pp_ld_s32((s + 68 /*internal_state.block_start*/)))))), (0));
                                    pp_st_s32((s + 68 /*internal_state.block_start*/), ((s32)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))));
                                    pp_car_cg_height_set(pp_ld_u32((s + 0 /*internal_state.strm*/)));
                                    ;
                                }
                                ;
                                if ((pp_ld_u32((pp_ld_u32((s + 0 /*internal_state.strm*/)) + 16 /*z_stream_s.avail_out*/)) == ((u32)(0))))
                                    return ((s32)(((0) ? 2 : 0)));
                            }
                        ;
                    }
                else
                    if (pp_ld_s32((s + 80 /*internal_state.match_available*/)))
                        {
                            ;
                            if (pp_func_800AA028(s, ((u32)(0)), ((u32)(pp_ld_u8((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)((pp_ld_u32((s + 84 /*internal_state.strstart*/)) - ((u32)(1)))) * 1u))))))
                                {
                                    {
                                        pp_car_crash_response(s, (((pp_ld_s32((s + 68 /*internal_state.block_start*/)) >= 0) ? ((u32)((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)(((u32)(pp_ld_s32((s + 68 /*internal_state.block_start*/))))) * 1u))) : ((u32)(0)))), ((u32)(((((s32)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))) - pp_ld_s32((s + 68 /*internal_state.block_start*/)))))), (0));
                                        pp_st_s32((s + 68 /*internal_state.block_start*/), ((s32)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))));
                                        pp_car_cg_height_set(pp_ld_u32((s + 0 /*internal_state.strm*/)));
                                        ;
                                    }
                                    ;
                                }
                            ({ u32 _t6 = (s + 84 /*internal_state.strstart*/); u32 _o = pp_ld_u32(_t6); u32 _n = (u32)(_o + 1); pp_st_u32(_t6, _n); _o; });
                            ({ u32 _t7 = (s + 92 /*internal_state.lookahead*/); u32 _o = pp_ld_u32(_t7); u32 _n = (u32)(_o - 1); pp_st_u32(_t7, _n); _o; });
                            if ((pp_ld_u32((pp_ld_u32((s + 0 /*internal_state.strm*/)) + 16 /*z_stream_s.avail_out*/)) == ((u32)(0))))
                                return ((s32)(0));
                        }
                    else
                        {
                            pp_st_s32((s + 80 /*internal_state.match_available*/), 1);
                            ({ u32 _t8 = (s + 84 /*internal_state.strstart*/); u32 _o = pp_ld_u32(_t8); u32 _n = (u32)(_o + 1); pp_st_u32(_t8, _n); _o; });
                            ({ u32 _t9 = (s + 92 /*internal_state.lookahead*/); u32 _o = pp_ld_u32(_t9); u32 _n = (u32)(_o - 1); pp_st_u32(_t9, _n); _o; });
                        }
            }
        if (pp_ld_s32((s + 80 /*internal_state.match_available*/)))
            {
                ;
                pp_func_800AA028(s, ((u32)(0)), ((u32)(pp_ld_u8((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)((pp_ld_u32((s + 84 /*internal_state.strstart*/)) - ((u32)(1)))) * 1u)))));
                pp_st_s32((s + 80 /*internal_state.match_available*/), 0);
            }
        {
            {
                pp_car_crash_response(s, (((pp_ld_s32((s + 68 /*internal_state.block_start*/)) >= 0) ? ((u32)((pp_ld_u32((s + 32 /*internal_state.window*/)) + (u32)(((u32)(pp_ld_s32((s + 68 /*internal_state.block_start*/))))) * 1u))) : ((u32)(0)))), ((u32)(((((s32)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))) - pp_ld_s32((s + 68 /*internal_state.block_start*/)))))), (1));
                pp_st_s32((s + 68 /*internal_state.block_start*/), ((s32)(pp_ld_u32((s + 84 /*internal_state.strstart*/)))));
                pp_car_cg_height_set(pp_ld_u32((s + 0 /*internal_state.strm*/)));
                ;
            }
            ;
            if ((pp_ld_u32((pp_ld_u32((s + 0 /*internal_state.strm*/)) + 16 /*z_stream_s.avail_out*/)) == ((u32)(0))))
                return ((s32)(((1) ? 2 : 0)));
        }
        ;
        return ((s32)(1));
    }
}

PPRet pp_thunk_car_spawn_at_checkpoint(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_car_spawn_at_checkpoint((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_spawn_at_checkpoint = { "car_spawn_at_checkpoint", 0x800AA708u, "i", 'i', 32, pp_thunk_car_spawn_at_checkpoint, 'g' };
