/*
 * _tr_flush_block — ends the current deflate block and writes it out.
 *
 * Library: zlib _tr_flush_block (trees.c), with its helpers init_block,
 * pqdownheap, gen_bitlen, gen_codes, build_tree, scan_tree, send_tree,
 * build_bl_tree, send_all_trees, _tr_stored_block, compress_block,
 * bi_reverse, bi_windup and copy_block compiled in as static functions.
 *
 * At compression level above 0 it builds the literal, distance and
 * bit-length trees and compares the dynamic and static sizes; otherwise the
 * size is stored_len + 5. The block is written stored (when buf is set and
 * that is no larger), with the static trees, or with dynamic trees. Then it
 * resets the block counters, and for the final block pads the bit buffer to a
 * byte boundary. Returns the compressed length so far in bytes.
 *
 * ROM: 0x800A99C8 (1632 bytes)
 */
#include "pp_rt.h"
#include "state.h"

static void pp_init_block(u32 s);
static void pp_pqdownheap(u32 s, u32 tree, s32 k);
static void pp_gen_bitlen(u32 s, u32 desc);
static void pp_gen_codes(u32 tree, s32 max_code, u32 bl_count);
static void pp_build_tree(u32 s, u32 desc);
static void pp_scan_tree(u32 s, u32 tree, s32 max_code);
static void pp_send_tree(u32 s, u32 tree, s32 max_code);
static s32 pp_build_bl_tree(u32 s);
static void pp_send_all_trees(u32 s, s32 lcodes, s32 dcodes, s32 blcodes);
static void pp__tr_stored_block(u32 s, u32 buf, u32 stored_len, s32 eof);
u32 pp__tr_flush_block(u32 s, u32 buf, u32 stored_len, s32 eof);
static void pp_compress_block(u32 s, u32 ltree, u32 dtree);
static u32 pp_bi_reverse(u32 code, s32 len);
static void pp_bi_windup(u32 s);
static void pp_copy_block(u32 s, u32 buf, u32 len, s32 header);

/* zlib init_block: clears the literal, distance and bit-length frequencies,
 * sets the end-of-block count to 1 and clears opt_len, static_len, last_lit
 * and matches. */
static
void pp_init_block(u32 s)
{
    {
        s32 n;
        for (n = 0; n < 256 + 1 + 29; n++)
            pp_st_u16(s + 120 /*internal_state.dyn_ltree*/ + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/, 0);
        for (n = 0; n < 30; n++)
            pp_st_u16(s + 2412 /*internal_state.dyn_dtree*/ + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/, 0);
        for (n = 0; n < 19; n++)
            pp_st_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/, 0);
        pp_st_u16(s + 120 /*internal_state.dyn_ltree*/ + 256 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/, 1);
        pp_st_u32(s + 5772 /*internal_state.opt_len*/, pp_st_u32(s + 5776 /*internal_state.static_len*/, 0));
        pp_st_u32(s + 5764 /*internal_state.last_lit*/, pp_st_u32(s + 5784 /*internal_state.matches*/, 0));
    }
}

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

/* zlib build_tree: builds a Huffman tree from the symbol frequencies of a
 * tree descriptor. */
static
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

/* zlib scan_tree: counts the run-length codes of a tree into the bit-length
 * tree frequencies. */
static
void pp_scan_tree(u32 s, u32 tree, s32 max_code)
{
    {
        s32 n;
        s32 prevlen = -1;
        s32 curlen;
        s32 nextlen = pp_ld_u16(tree + 0 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
        s32 count = 0;
        s32 max_count = 7;
        s32 min_count = 4;
        if (nextlen == 0)
            max_count = 138, min_count = 3;
        pp_st_u16(tree + (u32)(max_code + 1) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 65535);
        for (n = 0; n <= max_code; n++)
            {
                curlen = nextlen;
                nextlen = pp_ld_u16(tree + (u32)(n + 1) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                if (++count < max_count && curlen == nextlen)
                    {
                        continue;
                    }
                else
                    if (count < min_count)
                        {
                            ({ u32 _t1 = s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) + count)); });
                        }
                    else
                        if (curlen != 0)
                            {
                                if (curlen != prevlen)
                                    ({ u32 _t2 = s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
                                ({ u32 _t3 = s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                            }
                        else
                            if (count <= 10)
                                {
                                    ({ u32 _t4 = s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                                }
                            else
                                {
                                    ({ u32 _t5 = s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
                                }
                count = 0;
                prevlen = curlen;
                if (nextlen == 0)
                    {
                        max_count = 138, min_count = 3;
                    }
                else
                    if (curlen == nextlen)
                        {
                            max_count = 6, min_count = 3;
                        }
                    else
                        {
                            max_count = 7, min_count = 4;
                        }
            }
    }
}

/* zlib send_tree: writes a tree in run-length form using the bit-length
 * codes. */
static
void pp_send_tree(u32 s, u32 tree, s32 max_code)
{
    {
        s32 n;
        s32 prevlen = -1;
        s32 curlen;
        s32 nextlen = pp_ld_u16(tree + 0 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
        s32 count = 0;
        s32 max_count = 7;
        s32 min_count = 4;
        if (nextlen == 0)
            max_count = 138, min_count = 3;
        for (n = 0; n <= max_code; n++)
            {
                curlen = nextlen;
                nextlen = pp_ld_u16(tree + (u32)(n + 1) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                if (++count < max_count && curlen == nextlen)
                    {
                        continue;
                    }
                else
                    if (count < min_count)
                        {
                            do
                                {
                                    {
                                        s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                ({ u32 _t1 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                ({ u32 _t4 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) + ((u32)len - 8 * 2 * 1u))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t5 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                ({ u32 _t6 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t6, pp_ld_s32(_t6) + len); });
                                            }
                                    }
                                    ;
                                }
                            while (--count != 0);
                        }
                    else
                        if (curlen != 0)
                            {
                                if (curlen != prevlen)
                                    {
                                        {
                                            s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                                {
                                                    s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                    ({ u32 _t7 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t7, (u16)(pp_ld_u16(_t7) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                    {
                                                        {
                                                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t8 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t8); s32 _n = _o + 1; pp_st_s32(_t8, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                        }
                                                        ;
                                                        {
                                                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t9 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t9); s32 _n = _o + 1; pp_st_s32(_t9, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                        }
                                                        ;
                                                    }
                                                    ;
                                                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                    ({ u32 _t10 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t10, (s32)((u32)pp_ld_s32(_t10) + ((u32)len - 8 * 2 * 1u))); });
                                                }
                                            else
                                                {
                                                    ({ u32 _t11 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t11, (u16)(pp_ld_u16(_t11) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + (u32)curlen * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                    ({ u32 _t12 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t12, pp_ld_s32(_t12) + len); });
                                                }
                                        }
                                        ;
                                        count--;
                                    }
                                ;
                                {
                                    s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                    if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                        {
                                            s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                            ({ u32 _t13 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t13, (u16)(pp_ld_u16(_t13) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                            {
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t14 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t14); s32 _n = _o + 1; pp_st_s32(_t14, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                }
                                                ;
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t15 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t15); s32 _n = _o + 1; pp_st_s32(_t15, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                }
                                                ;
                                            }
                                            ;
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                            ({ u32 _t16 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t16, (s32)((u32)pp_ld_s32(_t16) + ((u32)len - 8 * 2 * 1u))); });
                                        }
                                    else
                                        {
                                            ({ u32 _t17 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t17, (u16)(pp_ld_u16(_t17) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 16 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                            ({ u32 _t18 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t18, pp_ld_s32(_t18) + len); });
                                        }
                                }
                                ;
                                {
                                    s32 len = 2;
                                    if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                        {
                                            s32 val = count - 3;
                                            ({ u32 _t19 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t19, (u16)(pp_ld_u16(_t19) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                            {
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t20 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t20); s32 _n = _o + 1; pp_st_s32(_t20, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                }
                                                ;
                                                {
                                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t21 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t21); s32 _n = _o + 1; pp_st_s32(_t21, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                }
                                                ;
                                            }
                                            ;
                                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                            ({ u32 _t22 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t22, (s32)((u32)pp_ld_s32(_t22) + ((u32)len - 8 * 2 * 1u))); });
                                        }
                                    else
                                        {
                                            ({ u32 _t23 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t23, (u16)(pp_ld_u16(_t23) | ((count - 3) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                            ({ u32 _t24 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t24, pp_ld_s32(_t24) + len); });
                                        }
                                }
                                ;
                            }
                        else
                            if (count <= 10)
                                {
                                    {
                                        s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                ({ u32 _t25 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t25, (u16)(pp_ld_u16(_t25) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t26 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t26); s32 _n = _o + 1; pp_st_s32(_t26, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t27 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t27); s32 _n = _o + 1; pp_st_s32(_t27, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                ({ u32 _t28 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t28, (s32)((u32)pp_ld_s32(_t28) + ((u32)len - 8 * 2 * 1u))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t29 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t29, (u16)(pp_ld_u16(_t29) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 17 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                ({ u32 _t30 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t30, pp_ld_s32(_t30) + len); });
                                            }
                                    }
                                    ;
                                    {
                                        s32 len = 3;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = count - 3;
                                                ({ u32 _t31 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t31, (u16)(pp_ld_u16(_t31) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t32 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t32); s32 _n = _o + 1; pp_st_s32(_t32, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t33 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t33); s32 _n = _o + 1; pp_st_s32(_t33, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                ({ u32 _t34 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t34, (s32)((u32)pp_ld_s32(_t34) + ((u32)len - 8 * 2 * 1u))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t35 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t35, (u16)(pp_ld_u16(_t35) | ((count - 3) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                ({ u32 _t36 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t36, pp_ld_s32(_t36) + len); });
                                            }
                                    }
                                    ;
                                }
                            else
                                {
                                    {
                                        s32 len = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                                ({ u32 _t37 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t37, (u16)(pp_ld_u16(_t37) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t38 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t38); s32 _n = _o + 1; pp_st_s32(_t38, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t39 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t39); s32 _n = _o + 1; pp_st_s32(_t39, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                ({ u32 _t40 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t40, (s32)((u32)pp_ld_s32(_t40) + ((u32)len - 8 * 2 * 1u))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t41 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t41, (u16)(pp_ld_u16(_t41) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + 18 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                ({ u32 _t42 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t42, pp_ld_s32(_t42) + len); });
                                            }
                                    }
                                    ;
                                    {
                                        s32 len = 7;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = count - 11;
                                                ({ u32 _t43 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t43, (u16)(pp_ld_u16(_t43) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t44 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t44); s32 _n = _o + 1; pp_st_s32(_t44, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t45 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t45); s32 _n = _o + 1; pp_st_s32(_t45, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                ({ u32 _t46 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t46, (s32)((u32)pp_ld_s32(_t46) + ((u32)len - 8 * 2 * 1u))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t47 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t47, (u16)(pp_ld_u16(_t47) | ((count - 11) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                ({ u32 _t48 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t48, pp_ld_s32(_t48) + len); });
                                            }
                                    }
                                    ;
                                }
                count = 0;
                prevlen = curlen;
                if (nextlen == 0)
                    {
                        max_count = 138, min_count = 3;
                    }
                else
                    if (curlen == nextlen)
                        {
                            max_count = 6, min_count = 3;
                        }
                    else
                        {
                            max_count = 7, min_count = 4;
                        }
            }
    }
}

/* zlib build_bl_tree: builds the bit-length tree and returns the index of
 * the last bit-length code to send. */
static
s32 pp_build_bl_tree(u32 s)
{
    {
        s32 max_blindex;
        pp_scan_tree(s, s + 120 /*internal_state.dyn_ltree*/, pp_ld_s32(s + 2812 /*internal_state.l_desc*/ + 4 /*tree_desc_s.max_code*/));
        pp_scan_tree(s, s + 2412 /*internal_state.dyn_dtree*/, pp_ld_s32(s + 2824 /*internal_state.d_desc*/ + 4 /*tree_desc_s.max_code*/));
        pp_build_tree(s, s + 2836 /*internal_state.bl_desc*/);
        for (max_blindex = 19 - 1; max_blindex >= 3; max_blindex--)
            {
                if (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + LD(zlib_bl_order, max_blindex, code_length_index) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/) != 0)
                    break;
            }
        ({ u32 _t1 = s + 5772 /*internal_state.opt_len*/; pp_st_u32(_t1, pp_ld_u32(_t1) + (u32)(3 * (max_blindex + 1) + 5 + 5 + 4)); });
        ;
        return max_blindex;
    }
}

/* zlib send_all_trees: writes the code counts, the bit-length code lengths
 * and the literal and distance trees of a dynamic block. */
static
void pp_send_all_trees(u32 s, s32 lcodes, s32 dcodes, s32 blcodes)
{
    {
        s32 rank;
        ;
        ;
        ;
        {
            s32 len = 5;
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                {
                    s32 val = lcodes - 257;
                    ({ u32 _t1 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    {
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                        }
                        ;
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                        }
                        ;
                    }
                    ;
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                    ({ u32 _t4 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) + ((u32)len - 8 * 2 * 1u))); });
                }
            else
                {
                    ({ u32 _t5 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) | ((lcodes - 257) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    ({ u32 _t6 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t6, pp_ld_s32(_t6) + len); });
                }
        }
        ;
        {
            s32 len = 5;
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                {
                    s32 val = dcodes - 1;
                    ({ u32 _t7 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t7, (u16)(pp_ld_u16(_t7) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    {
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t8 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t8); s32 _n = _o + 1; pp_st_s32(_t8, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                        }
                        ;
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t9 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t9); s32 _n = _o + 1; pp_st_s32(_t9, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                        }
                        ;
                    }
                    ;
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                    ({ u32 _t10 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t10, (s32)((u32)pp_ld_s32(_t10) + ((u32)len - 8 * 2 * 1u))); });
                }
            else
                {
                    ({ u32 _t11 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t11, (u16)(pp_ld_u16(_t11) | ((dcodes - 1) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    ({ u32 _t12 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t12, pp_ld_s32(_t12) + len); });
                }
        }
        ;
        {
            s32 len = 4;
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                {
                    s32 val = blcodes - 4;
                    ({ u32 _t13 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t13, (u16)(pp_ld_u16(_t13) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    {
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t14 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t14); s32 _n = _o + 1; pp_st_s32(_t14, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                        }
                        ;
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t15 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t15); s32 _n = _o + 1; pp_st_s32(_t15, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                        }
                        ;
                    }
                    ;
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                    ({ u32 _t16 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t16, (s32)((u32)pp_ld_s32(_t16) + ((u32)len - 8 * 2 * 1u))); });
                }
            else
                {
                    ({ u32 _t17 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t17, (u16)(pp_ld_u16(_t17) | ((blcodes - 4) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    ({ u32 _t18 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t18, pp_ld_s32(_t18) + len); });
                }
        }
        ;
        for (rank = 0; rank < blcodes; rank++)
            {
                ;
                {
                    s32 len = 3;
                    if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                        {
                            s32 val = pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + LD(zlib_bl_order, rank, code_length_index) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                            ({ u32 _t19 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t19, (u16)(pp_ld_u16(_t19) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                            {
                                {
                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t20 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t20); s32 _n = _o + 1; pp_st_s32(_t20, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                }
                                ;
                                {
                                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t21 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t21); s32 _n = _o + 1; pp_st_s32(_t21, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                }
                                ;
                            }
                            ;
                            pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                            ({ u32 _t22 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t22, (s32)((u32)pp_ld_s32(_t22) + ((u32)len - 8 * 2 * 1u))); });
                        }
                    else
                        {
                            ({ u32 _t23 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t23, (u16)(pp_ld_u16(_t23) | (pp_ld_u16(s + 2656 /*internal_state.bl_tree*/ + LD(zlib_bl_order, rank, code_length_index) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                            ({ u32 _t24 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t24, pp_ld_s32(_t24) + len); });
                        }
                }
                ;
            }
        ;
        pp_send_tree(s, s + 120 /*internal_state.dyn_ltree*/, lcodes - 1);
        ;
        pp_send_tree(s, s + 2412 /*internal_state.dyn_dtree*/, dcodes - 1);
        ;
    }
}

/* zlib _tr_stored_block: writes a stored block. */
static
void pp__tr_stored_block(u32 s, u32 buf, u32 stored_len, s32 eof)
{
    {
        {
            s32 len = 3;
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                {
                    s32 val = (0 << 1) + eof;
                    ({ u32 _t1 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    {
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                        }
                        ;
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                        }
                        ;
                    }
                    ;
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                    ({ u32 _t4 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) + ((u32)len - 8 * 2 * 1u))); });
                }
            else
                {
                    ({ u32 _t5 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) | (((0 << 1) + eof) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    ({ u32 _t6 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t6, pp_ld_s32(_t6) + len); });
                }
        }
        ;
        pp_st_u32(s + 5780 /*internal_state.compressed_len*/, (pp_ld_u32(s + 5780 /*internal_state.compressed_len*/) + 3 + 7) & (u32)~7);
        ({ u32 _t7 = s + 5780 /*internal_state.compressed_len*/; pp_st_u32(_t7, pp_ld_u32(_t7) + ((stored_len + 4) << 3)); });
        pp_copy_block(s, buf, stored_len, 1);
    }
}

u32 pp__tr_flush_block(u32 s, u32 buf, u32 stored_len, s32 eof)
{
    {
        u32 opt_lenb;
        u32 static_lenb;
        s32 max_blindex = 0;
        if (pp_ld_s32(s + 108 /*internal_state.level*/) > 0)
            {
                pp_build_tree(s, s + 2812 /*internal_state.l_desc*/);
                ;
                pp_build_tree(s, s + 2824 /*internal_state.d_desc*/);
                ;
                max_blindex = pp_build_bl_tree(s);
                opt_lenb = (pp_ld_u32(s + 5772 /*internal_state.opt_len*/) + 3 + 7) >> 3;
                static_lenb = (pp_ld_u32(s + 5776 /*internal_state.static_len*/) + 3 + 7) >> 3;
                ;
                if (static_lenb <= opt_lenb)
                    opt_lenb = static_lenb;
            }
        else
            {
                ;
                opt_lenb = static_lenb = stored_len + 5;
            }
        if (stored_len + 4 <= opt_lenb && buf != 0)
            {
                pp__tr_stored_block(s, buf, stored_len, eof);
            }
        else
            if (static_lenb == opt_lenb)
                {
                    {
                        s32 len = 3;
                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                            {
                                s32 val = (1 << 1) + eof;
                                ({ u32 _t1 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                {
                                    {
                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                    }
                                    ;
                                    {
                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                    }
                                    ;
                                }
                                ;
                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                ({ u32 _t4 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) + ((u32)len - 8 * 2 * 1u))); });
                            }
                        else
                            {
                                ({ u32 _t5 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) | (((1 << 1) + eof) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                ({ u32 _t6 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t6, pp_ld_s32(_t6) + len); });
                            }
                    }
                    ;
                    pp_compress_block(s, 0x801249F0u, 0x80124E70u);
                    ({ u32 _t7 = s + 5780 /*internal_state.compressed_len*/; pp_st_u32(_t7, pp_ld_u32(_t7) + (3 + pp_ld_u32(s + 5776 /*internal_state.static_len*/))); });
                }
            else
                {
                    {
                        s32 len = 3;
                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                            {
                                s32 val = (2 << 1) + eof;
                                ({ u32 _t8 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t8, (u16)(pp_ld_u16(_t8) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                {
                                    {
                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t9 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t9); s32 _n = _o + 1; pp_st_s32(_t9, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                    }
                                    ;
                                    {
                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t10 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t10); s32 _n = _o + 1; pp_st_s32(_t10, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                    }
                                    ;
                                }
                                ;
                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                ({ u32 _t11 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t11, (s32)((u32)pp_ld_s32(_t11) + ((u32)len - 8 * 2 * 1u))); });
                            }
                        else
                            {
                                ({ u32 _t12 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t12, (u16)(pp_ld_u16(_t12) | (((2 << 1) + eof) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                ({ u32 _t13 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t13, pp_ld_s32(_t13) + len); });
                            }
                    }
                    ;
                    pp_send_all_trees(s, pp_ld_s32(s + 2812 /*internal_state.l_desc*/ + 4 /*tree_desc_s.max_code*/) + 1, pp_ld_s32(s + 2824 /*internal_state.d_desc*/ + 4 /*tree_desc_s.max_code*/) + 1, max_blindex + 1);
                    pp_compress_block(s, s + 120 /*internal_state.dyn_ltree*/, s + 2412 /*internal_state.dyn_dtree*/);
                    ({ u32 _t14 = s + 5780 /*internal_state.compressed_len*/; pp_st_u32(_t14, pp_ld_u32(_t14) + (3 + pp_ld_u32(s + 5772 /*internal_state.opt_len*/))); });
                }
        ;
        pp_init_block(s);
        if (eof)
            {
                pp_bi_windup(s);
                ({ u32 _t15 = s + 5780 /*internal_state.compressed_len*/; pp_st_u32(_t15, pp_ld_u32(_t15) + 7); });
            }
        ;
        return pp_ld_u32(s + 5780 /*internal_state.compressed_len*/) >> 3;
    }
}

PPRet pp_thunk__tr_flush_block(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp__tr_flush_block(a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info__tr_flush_block = { "_tr_flush_block", 0x800A99C8u, "iiii", 'i', 32, pp_thunk__tr_flush_block, 'g' };

/* zlib compress_block: sends the buffered symbols using the given trees. */
static
void pp_compress_block(u32 s, u32 ltree, u32 dtree)
{
    {
        u32 dist;
        s32 lc;
        u32 lx = 0;
        u32 code;
        s32 extra;
        if (pp_ld_u32(s + 5764 /*internal_state.last_lit*/) != 0)
            do
                {
                    dist = pp_ld_u16(pp_ld_u32(s + 5768 /*internal_state.d_buf*/) + lx * 2u);
                    lc = pp_ld_u8(pp_ld_u32(s + 5756 /*internal_state.l_buf*/) + lx++ * 1u);
                    if (dist == 0)
                        {
                            {
                                s32 len = pp_ld_u16(ltree + (u32)lc * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                    {
                                        s32 val = pp_ld_u16(ltree + (u32)lc * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                        ({ u32 _t1 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                        {
                                            {
                                                pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                            }
                                            ;
                                            {
                                                pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                            }
                                            ;
                                        }
                                        ;
                                        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                        ({ u32 _t4 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) + ((u32)len - 8 * 2 * 1u))); });
                                    }
                                else
                                    {
                                        ({ u32 _t5 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) | (pp_ld_u16(ltree + (u32)lc * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                        ({ u32 _t6 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t6, pp_ld_s32(_t6) + len); });
                                    }
                            }
                            ;
                            ;
                        }
                    else
                        {
                            code = LD(zlib_length_code, lc, code);
                            {
                                s32 len = pp_ld_u16(ltree + (code + 256 + 1) * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                    {
                                        s32 val = pp_ld_u16(ltree + (code + 256 + 1) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                        ({ u32 _t7 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t7, (u16)(pp_ld_u16(_t7) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                        {
                                            {
                                                pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t8 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t8); s32 _n = _o + 1; pp_st_s32(_t8, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                            }
                                            ;
                                            {
                                                pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t9 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t9); s32 _n = _o + 1; pp_st_s32(_t9, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                            }
                                            ;
                                        }
                                        ;
                                        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                        ({ u32 _t10 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t10, (s32)((u32)pp_ld_s32(_t10) + ((u32)len - 8 * 2 * 1u))); });
                                    }
                                else
                                    {
                                        ({ u32 _t11 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t11, (u16)(pp_ld_u16(_t11) | (pp_ld_u16(ltree + (code + 256 + 1) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                        ({ u32 _t12 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t12, pp_ld_s32(_t12) + len); });
                                    }
                            }
                            ;
                            extra = pp_ld_s32(0x8011E888u + code * 4u);
                            if (extra != 0)
                                {
                                    lc = lc - pp_ld_s32(0x80152578u + code * 4u);
                                    {
                                        s32 len = extra;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = lc;
                                                ({ u32 _t13 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t13, (u16)(pp_ld_u16(_t13) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t14 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t14); s32 _n = _o + 1; pp_st_s32(_t14, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t15 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t15); s32 _n = _o + 1; pp_st_s32(_t15, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                ({ u32 _t16 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t16, (s32)((u32)pp_ld_s32(_t16) + ((u32)len - 8 * 2 * 1u))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t17 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t17, (u16)(pp_ld_u16(_t17) | (lc << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                ({ u32 _t18 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t18, pp_ld_s32(_t18) + len); });
                                            }
                                    }
                                    ;
                                }
                            dist--;
                            code = (u32)(dist < 256 ? (s32)LD(zlib_dist_code, dist, code) : (s32)LD(zlib_dist_code, 256 + (dist >> 7), code));
                            ;
                            {
                                s32 len = pp_ld_u16(dtree + code * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                                if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                    {
                                        s32 val = pp_ld_u16(dtree + code * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                                        ({ u32 _t19 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t19, (u16)(pp_ld_u16(_t19) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                        {
                                            {
                                                pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t20 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t20); s32 _n = _o + 1; pp_st_s32(_t20, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                            }
                                            ;
                                            {
                                                pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t21 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t21); s32 _n = _o + 1; pp_st_s32(_t21, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                            }
                                            ;
                                        }
                                        ;
                                        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                        ({ u32 _t22 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t22, (s32)((u32)pp_ld_s32(_t22) + ((u32)len - 8 * 2 * 1u))); });
                                    }
                                else
                                    {
                                        ({ u32 _t23 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t23, (u16)(pp_ld_u16(_t23) | (pp_ld_u16(dtree + code * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                        ({ u32 _t24 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t24, pp_ld_s32(_t24) + len); });
                                    }
                            }
                            ;
                            extra = pp_ld_s32(0x8011E8FCu + code * 4u);
                            if (extra != 0)
                                {
                                    dist = dist - (u32)pp_ld_s32(0x80152600u + code * 4u);
                                    {
                                        s32 len = extra;
                                        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                                            {
                                                s32 val = (s32)dist;
                                                ({ u32 _t25 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t25, (u16)(pp_ld_u16(_t25) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                {
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t26 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t26); s32 _n = _o + 1; pp_st_s32(_t26, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                                                    }
                                                    ;
                                                    {
                                                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t27 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t27); s32 _n = _o + 1; pp_st_s32(_t27, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                                                    }
                                                    ;
                                                }
                                                ;
                                                pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                                                ({ u32 _t28 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t28, (s32)((u32)pp_ld_s32(_t28) + ((u32)len - 8 * 2 * 1u))); });
                                            }
                                        else
                                            {
                                                ({ u32 _t29 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t29, (u16)(pp_ld_u16(_t29) | (dist << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                                                ({ u32 _t30 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t30, pp_ld_s32(_t30) + len); });
                                            }
                                    }
                                    ;
                                }
                        }
                    ;
                }
            while (lx < pp_ld_u32(s + 5764 /*internal_state.last_lit*/));
        {
            s32 len = pp_ld_u16(ltree + 256 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                {
                    s32 val = pp_ld_u16(ltree + 256 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/);
                    ({ u32 _t31 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t31, (u16)(pp_ld_u16(_t31) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    {
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t32 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t32); s32 _n = _o + 1; pp_st_s32(_t32, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                        }
                        ;
                        {
                            pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t33 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t33); s32 _n = _o + 1; pp_st_s32(_t33, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                        }
                        ;
                    }
                    ;
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)((u16)val >> ((8 * 2 * 1u - (u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/)) & 31)));
                    ({ u32 _t34 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t34, (s32)((u32)pp_ld_s32(_t34) + ((u32)len - 8 * 2 * 1u))); });
                }
            else
                {
                    ({ u32 _t35 = s + 5792 /*internal_state.bi_buf*/; pp_st_u16(_t35, (u16)(pp_ld_u16(_t35) | (pp_ld_u16(ltree + 256 * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31)))); });
                    ({ u32 _t36 = s + 5796 /*internal_state.bi_valid*/; pp_st_s32(_t36, pp_ld_s32(_t36) + len); });
                }
        }
        ;
        pp_st_s32(s + 5788 /*internal_state.last_eob_len*/, pp_ld_u16(ltree + 256 * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/));
    }
}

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

/* zlib bi_windup: flushes the bit buffer to a byte boundary. */
static
void pp_bi_windup(u32 s)
{
    {
        if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > 8)
            {
                {
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t1 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) & 255));
                    }
                    ;
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) >> 8));
                    }
                    ;
                }
                ;
            }
        else
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > 0)
                {
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)pp_ld_u16(s + 5792 /*internal_state.bi_buf*/));
                    }
                    ;
                }
        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, 0);
        pp_st_s32(s + 5796 /*internal_state.bi_valid*/, 0);
    }
}

/* zlib copy_block: byte-aligns the output and copies a block, with its
 * length header when header is set. */
static
void pp_copy_block(u32 s, u32 buf, u32 len, s32 header)
{
    {
        pp_bi_windup(s);
        pp_st_s32(s + 5788 /*internal_state.last_eob_len*/, 8);
        if (header)
            {
                {
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t1 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _o; }) * 1u, (u8)((u16)len & 255));
                    }
                    ;
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t2 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }) * 1u, (u8)((u16)len >> 8));
                    }
                    ;
                }
                ;
                {
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t3 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t3); s32 _n = _o + 1; pp_st_s32(_t3, _n); _o; }) * 1u, (u8)((u16)~len & 255));
                    }
                    ;
                    {
                        pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t4 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t4); s32 _n = _o + 1; pp_st_s32(_t4, _n); _o; }) * 1u, (u8)((u16)~len >> 8));
                    }
                    ;
                }
                ;
            }
        while (len--)
            {
                {
                    pp_st_u8(pp_ld_u32(s + 4 /*internal_state.pending_buf*/) + (u32)({ u32 _t5 = s + 12 /*internal_state.pending*/; s32 _o = pp_ld_s32(_t5); s32 _n = _o + 1; pp_st_s32(_t5, _n); _o; }) * 1u, pp_ld_u8(buf++));
                }
                ;
            }
    }
}
