/*
 * build_tree — builds a Huffman tree from symbol frequencies.
 *
 * Library: zlib build_tree (trees.c), with pqdownheap, gen_bitlen, gen_codes
 * and bi_reverse as static helpers.
 *
 * Takes the tree descriptor desc, puts the symbols with non-zero frequency on
 * a heap (forcing at least two codes), repeatedly merges the two lowest
 * frequencies, then derives code lengths with gen_bitlen (limited to the
 * descriptor's max_length) and the codes with gen_codes. Updates opt_len,
 * static_len and the descriptor's max_code.
 *
 * ROM: 0x800A9390 (896 bytes)
 */
#include "pp_rt.h"

static void pp_pqdownheap(u32 s, u32 tree, s32 k);
static void pp_gen_bitlen(u32 s, u32 desc);
static void pp_gen_codes(u32 tree, s32 max_code, u32 bl_count);
void pp_build_tree(u32 s, u32 desc);
static u32 pp_bi_reverse(u32 code, s32 len);

/* zlib pqdownheap: moves node k down the heap, breaking frequency ties by
 * depth. */
static
void pp_pqdownheap(u32 s, u32 tree, s32 k)
{
    {
        s32 v = pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)k * 4u);
        s32 j = k << 1;
        while (j <= pp_ld_s32(s + 5172 /*internal_state.heap_len*/))
            {
                if (j < pp_ld_s32(s + 5172 /*internal_state.heap_len*/) && (pp_ld_u16(tree + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)(j + 1) * 4u) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) < pp_ld_u16(tree + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)j * 4u) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) || (pp_ld_u16(tree + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)(j + 1) * 4u) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) == pp_ld_u16(tree + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)j * 4u) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) && pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)(j + 1) * 4u) * 1u) <= pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)j * 4u) * 1u))))
                    {
                        j++;
                    }
                if (pp_ld_u16(tree + (u32)v * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) < pp_ld_u16(tree + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)j * 4u) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) || (pp_ld_u16(tree + (u32)v * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) == pp_ld_u16(tree + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)j * 4u) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) && pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)v * 1u) <= pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)j * 4u) * 1u)))
                    break;
                pp_st_s32(s + 2880 /*internal_state.heap*/ + (u32)k * 4u, pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)j * 4u));
                k = j;
                j = j << 1;
            }
        pp_st_s32(s + 2880 /*internal_state.heap*/ + (u32)k * 4u, v);
    }
}

/* zlib gen_bitlen: computes the code length of every symbol, limiting them
 * to max_length, and accumulates opt_len and static_len. */
static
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

/* zlib gen_codes: assigns the canonical code to every symbol with a non-zero
 * length. */
static
void pp_gen_codes(u32 tree, s32 max_code, u32 bl_count)
{
    PP_FRAME(_fp, 32);
    {
        u16 code = 0;
        s32 bits;
        s32 n;
        for (bits = 1; bits <= 15; bits++)
            {
                pp_st_u16(_fp + 0 + (u32)bits * 2u, code = (u16)((code + pp_ld_u16(bl_count + (u32)(bits - 1) * 2u)) << 1));
            }
        ;
        ;
        for (n = 0; n <= max_code; n++)
            {
                s32 len = pp_ld_u16(tree + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                if (len == 0)
                    continue;
                pp_st_u16(tree + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/, (u16)pp_bi_reverse(({ u32 _t1 = _fp + 0 + (u32)len * 2u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }), len));
                ;
            }
    }
}

void pp_build_tree(u32 s, u32 desc)
{
    {
        u32 tree = pp_ld_u32(desc + 0 /*tree_desc_s.dyn_tree*/);
        u32 stree = pp_ld_u32(pp_ld_u32(desc + 8 /*tree_desc_s.stat_desc*/) + 0 /*static_tree_desc_s.static_tree*/);
        s32 elems = pp_ld_s32(pp_ld_u32(desc + 8 /*tree_desc_s.stat_desc*/) + 12 /*static_tree_desc_s.elems*/);
        s32 n;
        s32 m;
        s32 max_code = -1;
        s32 node;
        pp_st_s32(s + 5172 /*internal_state.heap_len*/, 0), pp_st_s32(s + 5176 /*internal_state.heap_max*/, 2 * (256 + 1 + 29) + 1);
        for (n = 0; n < elems; n++)
            {
                if (pp_ld_u16(tree + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) != 0)
                    {
                        pp_st_s32(s + 2880 /*internal_state.heap*/ + (u32)({ u32 _t1 = s + 5172 /*internal_state.heap_len*/; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _n; }) * 4u, max_code = n);
                        pp_st_u8(s + 5180 /*internal_state.depth*/ + (u32)n * 1u, 0);
                    }
                else
                    {
                        pp_st_u16(tree + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 0);
                    }
            }
        while (pp_ld_s32(s + 5172 /*internal_state.heap_len*/) < 2)
            {
                node = pp_st_s32(s + 2880 /*internal_state.heap*/ + (u32)({ u32 _t2 = s + 5172 /*internal_state.heap_len*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _n; }) * 4u, max_code < 2 ? ++max_code : 0);
                pp_st_u16(tree + (u32)node * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/, 1);
                pp_st_u8(s + 5180 /*internal_state.depth*/ + (u32)node * 1u, 0);
                ({ u32 _t3 = s + 5772 /*internal_state.opt_len*/; u32 _o = pp_ld_u32(_t3); u32 _n = _o - 1; pp_st_u32(_t3, _n); _o; });
                if (stree)
                    ({ u32 _t4 = s + 5776 /*internal_state.static_len*/; pp_st_u32(_t4, pp_ld_u32(_t4) - pp_ld_u16(stree + (u32)node * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/)); });
            }
        pp_st_s32(desc + 4 /*tree_desc_s.max_code*/, max_code);
        for (n = pp_div_s32(pp_ld_s32(s + 5172 /*internal_state.heap_len*/), 2); n >= 1; n--)
            pp_pqdownheap(s, tree, n);
        node = elems;
        do
            {
                {
                    n = pp_ld_s32(s + 2880 /*internal_state.heap*/ + 1 * 4u);
                    pp_st_s32(s + 2880 /*internal_state.heap*/ + 1 * 4u, pp_ld_s32(s + 2880 /*internal_state.heap*/ + (u32)({ u32 _t5 = s + 5172 /*internal_state.heap_len*/; s32 _o = pp_ld_s32(_t5); s32 _n = _o - 1; pp_st_s32(_t5, _n); _o; }) * 4u));
                    pp_pqdownheap(s, tree, 1);
                }
                ;
                m = pp_ld_s32(s + 2880 /*internal_state.heap*/ + 1 * 4u);
                pp_st_s32(s + 2880 /*internal_state.heap*/ + (u32)({ u32 _t6 = s + 5176 /*internal_state.heap_max*/; s32 _o = pp_ld_s32(_t6); s32 _n = _o - 1; pp_st_s32(_t6, _n); _n; }) * 4u, n);
                pp_st_s32(s + 2880 /*internal_state.heap*/ + (u32)({ u32 _t7 = s + 5176 /*internal_state.heap_max*/; s32 _o = pp_ld_s32(_t7); s32 _n = _o - 1; pp_st_s32(_t7, _n); _n; }) * 4u, m);
                pp_st_u16(tree + (u32)node * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/, (u16)(pp_ld_u16(tree + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) + pp_ld_u16(tree + (u32)m * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/)));
                pp_st_u8(s + 5180 /*internal_state.depth*/ + (u32)node * 1u, (u8)((pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)n * 1u) >= pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)m * 1u) ? (s32)pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)n * 1u) : (s32)pp_ld_u8(s + 5180 /*internal_state.depth*/ + (u32)m * 1u)) + 1));
                pp_st_u16(tree + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.dad*/, pp_st_u16(tree + (u32)m * 4u + 2 /*ct_data_s.dl*/ + 0 /*.dad*/, (u16)node));
                pp_st_s32(s + 2880 /*internal_state.heap*/ + 1 * 4u, node++);
                pp_pqdownheap(s, tree, 1);
            }
        while (pp_ld_s32(s + 5172 /*internal_state.heap_len*/) >= 2);
        pp_st_s32(s + 2880 /*internal_state.heap*/ + (u32)({ u32 _t8 = s + 5176 /*internal_state.heap_max*/; s32 _o = pp_ld_s32(_t8); s32 _n = _o - 1; pp_st_s32(_t8, _n); _n; }) * 4u, pp_ld_s32(s + 2880 /*internal_state.heap*/ + 1 * 4u));
        pp_gen_bitlen(s, desc);
        pp_gen_codes(tree, max_code, s + 2848 /*internal_state.bl_count*/);
    }
}

PPRet pp_thunk_build_tree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_build_tree(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_build_tree = { "build_tree", 0x800A9390u, "ii", 'v', 32, pp_thunk_build_tree, 'g' };

/* zlib bi_reverse: reverses the low len bits of a code. */
static
u32 pp_bi_reverse(u32 code, s32 len)
{
    {
        u32 res = 0;
        do
            {
                res = res | (code & 1);
                code = code >> 1, res = res << 1;
            }
        while (--len > 0);
        return res >> 1;
    }
}
