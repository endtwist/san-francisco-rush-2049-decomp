/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_crash_detect
 *   ROM addr : 0x800A9390   size: 896 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_crash_detect.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800A928C(u32 s, u32 tree, s32 k);
static void pp_func_800A9054(u32 s, u32 desc);
static void pp_car_collision_update(u32 tree, s32 max_code, u32 bl_count);
void pp_car_crash_detect(u32 s, u32 desc);
static u32 pp_func_800A8F38(u32 code, s32 len);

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

/* car_crash_detect @ 0x800A9390: mechanically ported by port.py */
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

PPRet pp_thunk_car_crash_detect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_crash_detect((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_crash_detect = { "car_crash_detect", 0x800A9390u, "ii", 'v', 32, pp_thunk_car_crash_detect, 'g' };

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
