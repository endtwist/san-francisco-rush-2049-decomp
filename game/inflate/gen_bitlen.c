/*
 * gen_bitlen — zlib gen_bitlen: compute Huffman code lengths from the heap.
 *
 * Walks the finished Huffman tree held in the deflate state's heap (from
 * heap_max upward) and stores each node's code length in the tree. Lengths
 * above the descriptor's max_length are clamped, and the resulting
 * over-subscription is repaired by moving codes to shorter or longer
 * lengths until the counts balance. Fills bl_count[] and adds the cost of
 * the coded data to opt_len (and to static_len when a static tree is
 * given), counting any extra bits.
 *
 * ROM: 0x800A9054 (568 bytes)
 */
#include "pp_rt.h"

void pp_gen_bitlen(u32 s, u32 desc);

void pp_gen_bitlen(u32 s, u32 desc)
{
    {
        u32 tree = pp_ld_u32(desc + 0 /*tree_desc_s.dyn_tree*/);
        s32 max_code = pp_ld_s32(desc + 4 /*tree_desc_s.max_code*/);
        u32 stree = pp_ld_u32(pp_ld_u32(desc + 8 /*tree_desc_s.stat_desc*/) + 0 /*static_tree_desc_s.static_tree*/);
        u32 extra = pp_ld_u32(pp_ld_u32(desc + 8 /*tree_desc_s.stat_desc*/) + 4 /*static_tree_desc_s.extra_bits*/);
        s32 base = pp_ld_s32(pp_ld_u32(desc + 8 /*tree_desc_s.stat_desc*/) + 8 /*static_tree_desc_s.extra_base*/);
        s32 max_length = pp_ld_s32(pp_ld_u32(desc + 8 /*tree_desc_s.stat_desc*/) + 16 /*static_tree_desc_s.max_length*/);
        s32 h;
        s32 n;
        s32 m;
        s32 bits;
        s32 xbits;
        u16 f;
        s32 overflow = 0;
        for (bits = 0; bits <= 15; bits++)
            pp_st_u16(s + 2848 /*internal_state.bl_count*/ + (u32)bits * 2u, 0);
        pp_st_u16(tree + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)pp_ld_s32(s + 5176 /*internal_state.heap_max*/) * 4u) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 0);
        for (h = pp_ld_s32(s + 5176 /*internal_state.heap_max*/) + 1; h < 2 * (256 + 1 + 29) + 1; h++)
            {
                n = pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)h * 4u);
                bits = pp_ld_u16(tree + pp_ld_u16(tree + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.dad*/) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/) + 1;
                if (bits > max_length)
                    bits = max_length, overflow++;
                pp_st_u16(tree + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, (u16)bits);
                if (n > max_code)
                    continue;
                ({ u32 _t1 = s + 2848 /*internal_state.bl_count*/ + (u32)bits * 2u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
                xbits = 0;
                if (n >= base)
                    xbits = pp_ld_s32(extra + (u32)(n - base) * 4u);
                f = pp_ld_u16(tree + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/);
                ({ u32 _t2 = s + 5772 /*internal_state.opt_len*/; pp_st_u32(_t2, pp_ld_u32(_t2) + f * (u32)(bits + xbits)); });
                if (stree)
                    ({ u32 _t3 = s + 5776 /*internal_state.static_len*/; pp_st_u32(_t3, pp_ld_u32(_t3) + f * (u32)(pp_ld_u16(stree + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/) + xbits)); });
            }
        if (overflow == 0)
            return;
        ;
        do
            {
                bits = max_length - 1;
                while (pp_ld_u16(s + 2848 /*internal_state.bl_count*/ + (u32)bits * 2u) == 0)
                    bits--;
                ({ u32 _t4 = s + 2848 /*internal_state.bl_count*/ + (u32)bits * 2u; u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o - 1); pp_st_u16(_t4, _n); _o; });
                ({ u32 _t5 = s + 2848 /*internal_state.bl_count*/ + (u32)(bits + 1) * 2u; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) + 2)); });
                ({ u32 _t6 = s + 2848 /*internal_state.bl_count*/ + (u32)max_length * 2u; u16 _o = pp_ld_u16(_t6); u16 _n = (u16)(_o - 1); pp_st_u16(_t6, _n); _o; });
                overflow = overflow - 2;
            }
        while (overflow > 0);
        for (bits = max_length; bits != 0; bits--)
            {
                n = pp_ld_u16(s + 2848 /*internal_state.bl_count*/ + (u32)bits * 2u);
                while (n != 0)
                    {
                        m = pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)--h * 4u);
                        if (m > max_code)
                            continue;
                        if (pp_ld_u16(tree + (u32)m * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/) != (u32)bits)
                            {
                                ;
                                ({ u32 _t7 = s + 5772 /*internal_state.opt_len*/; pp_st_u32(_t7, pp_ld_u32(_t7) + (u32)((bits - pp_ld_u16(tree + (u32)m * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/)) * pp_ld_u16(tree + (u32)m * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/))); });
                                pp_st_u16(tree + (u32)m * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, (u16)bits);
                            }
                        n--;
                    }
            }
    }
}

PPRet pp_thunk_gen_bitlen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gen_bitlen(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_gen_bitlen = { "gen_bitlen", 0x800A9054u, "ii", 'v', 32, pp_thunk_gen_bitlen, 'g' };
