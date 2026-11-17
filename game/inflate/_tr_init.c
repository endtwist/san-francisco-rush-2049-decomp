/*
 * _tr_init — initialises the deflate tree state.
 *
 * Library: zlib _tr_init (trees.c), with tr_static_init, init_block, gen_codes
 * and bi_reverse as static helpers.
 *
 * On first use it builds the static length, distance and Huffman tables
 * (guarded by a flag at 0x8011EA10), then points the literal, distance and
 * bit-length tree descriptors at the stream's trees and their static
 * descriptions, clears the bit buffer and compressed length, and calls
 * init_block.
 *
 * ROM: 0x800AAB3C (812 bytes)
 */
#include "pp_rt.h"

static void pp_tr_static_init(void);
void pp__tr_init(u32 s);
static void pp_init_block(u32 s);
static void pp_gen_codes(u32 tree, s32 max_code, u32 bl_count);
static u32 pp_bi_reverse(u32 code, s32 len);

/* The static local static_init_done lives at 0x8011EA10. */

/* zlib tr_static_init: builds the static length, distance and Huffman tables
 * once. */
static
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
        length = 0;
        for (code = 0; code < 29 - 1; code++)
            {
                pp_st_s32(0x80152578u + (u32)code * 4u, length);
                for (n = 0; n < (1 << (pp_ld_s32(0x8011E888u + (u32)code * 4u) & 31)); n++)
                    {
                        pp_st_u8(0x80152468u + (u32)length++ * 1u, (u8)code);
                    }
            }
        ;
        pp_st_u8(0x80152468u + (u32)(length - 1) * 1u, (u8)code);
        dist = 0;
        for (code = 0; code < 16; code++)
            {
                pp_st_s32(0x80152600u + (u32)code * 4u, dist);
                for (n = 0; n < (1 << (pp_ld_s32(0x8011E8FCu + (u32)code * 4u) & 31)); n++)
                    {
                        pp_st_u8(0x80152260u + (u32)dist++ * 1u, (u8)code);
                    }
            }
        ;
        dist = dist >> 7;
        for (; code < 30; code++)
            {
                pp_st_s32(0x80152600u + (u32)code * 4u, dist << 7);
                for (n = 0; n < (1 << ((pp_ld_s32(0x8011E8FCu + (u32)code * 4u) - 7) & 31)); n++)
                    {
                        pp_st_u8(0x80152260u + (u32)(256 + dist++) * 1u, (u8)code);
                    }
            }
        ;
        for (bits = 0; bits <= 15; bits++)
            pp_st_u16(_fp + 8 + (u32)bits * 2u, 0);
        n = 0;
        while (n <= 143)
            pp_st_u16(0x801249F0u + (u32)n++ * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 8), ({ u32 _t1 = _fp + 8 + 8 * 2u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
        while (n <= 255)
            pp_st_u16(0x801249F0u + (u32)n++ * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 9), ({ u32 _t2 = _fp + 8 + 9 * 2u; u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
        while (n <= 279)
            pp_st_u16(0x801249F0u + (u32)n++ * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 7), ({ u32 _t3 = _fp + 8 + 7 * 2u; u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
        while (n <= 287)
            pp_st_u16(0x801249F0u + (u32)n++ * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 8), ({ u32 _t4 = _fp + 8 + 8 * 2u; u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
        pp_gen_codes(0x801249F0u, 256 + 1 + 29 + 1, _fp + 8);
        for (n = 0; n < 30; n++)
            {
                pp_st_u16(0x80124E70u + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/, 5);
                pp_st_u16(0x80124E70u + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/, (u16)pp_bi_reverse((u32)n, 5));
            }
        pp_st_s32(0x8011EA10u, 1);
    }
}

void pp__tr_init(u32 s)
{
    {
        pp_tr_static_init();
        pp_st_u32(s + 5780 /*internal_state.compressed_len*/, 0);
        pp_st_u32(s + 2812 /*internal_state.l_desc*/ + 0 /*tree_desc_s.dyn_tree*/, s + 120 /*internal_state.dyn_ltree*/);
        pp_st_u32(s + 2812 /*internal_state.l_desc*/ + 8 /*tree_desc_s.stat_desc*/, 0x8011E9D4u);
        pp_st_u32(s + 2824 /*internal_state.d_desc*/ + 0 /*tree_desc_s.dyn_tree*/, s + 2412 /*internal_state.dyn_dtree*/);
        pp_st_u32(s + 2824 /*internal_state.d_desc*/ + 8 /*tree_desc_s.stat_desc*/, 0x8011E9E8u);
        pp_st_u32(s + 2836 /*internal_state.bl_desc*/ + 0 /*tree_desc_s.dyn_tree*/, s + 2656 /*internal_state.bl_tree*/);
        pp_st_u32(s + 2836 /*internal_state.bl_desc*/ + 8 /*tree_desc_s.stat_desc*/, 0x8011E9FCu);
        pp_st_u16(s + 5792 /*internal_state.bi_buf*/, 0);
        pp_st_s32(s + 5796 /*internal_state.bi_valid*/, 0);
        pp_st_s32(s + 5788 /*internal_state.last_eob_len*/, 8);
        pp_init_block(s);
    }
}

PPRet pp_thunk__tr_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp__tr_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info__tr_init = { "_tr_init", 0x800AAB3Cu, "i", 'v', 32, pp_thunk__tr_init, 'g' };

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
