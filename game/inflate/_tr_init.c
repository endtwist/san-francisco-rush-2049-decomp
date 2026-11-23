/*
 * _tr_init — initialises the deflate tree state.
 *
 * Library: zlib _tr_init (trees.c), with tr_static_init as a static helper
 * (init_block and gen_codes are the converted functions, called directly).
 *
 * On first use it builds the static length, distance and Huffman tables
 * (guarded by a flag at 0x8011EA10), then points the literal, distance and
 * bit-length tree descriptors at the stream's trees and their static
 * descriptions, clears the bit buffer and compressed length, and calls
 * init_block.
 *
 * ROM: 0x800AAB3C (812 bytes)
 *
 * dc-direct: 0x800A81FC=inflate/init_block.c, 0x800A8F64=inflate/gen_codes.c
 * dc-keep: 8011E888-8011E973   (the extra-bit tables are ROM constants: the variants keep them valid)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "deflate_native.h"
#include "native/nat.h"

void _tr_init(internal_state *s);
void init_block(internal_state *s);
void gen_codes(ct_data_s *tree, s32 max_code, const u16 *bl_count);

/* zlib tr_static_init: builds the static length, distance and Huffman tables once (the flag static_init_done is zlib's static_init_done) */
static void tr_static_init(void)
{
    u16 bl_count[16];
    s32 n;
    s32 bits;
    s32 length;
    s32 code;
    s32 dist;

    if (static_init_done)
        return;
    length = 0;
    for (code = 0; code < LENGTH_CODES - 1; code++) {
        base_length[code] = length;
        for (n = 0; n < (1 << (extra_lbits[code] & 31)); n++)
            zlib_length_code[length++].code = (u8)code;
    }
    zlib_length_code[length - 1].code = (u8)code;
    dist = 0;
    for (code = 0; code < 16; code++) {
        base_dist[code] = dist;
        for (n = 0; n < (1 << (extra_dbits[code] & 31)); n++)
            zlib_dist_code[dist++].code = (u8)code;
    }
    dist = dist >> 7;
    for (; code < D_CODES; code++) {
        base_dist[code] = dist << 7;
        for (n = 0; n < (1 << ((extra_dbits[code] - 7) & 31)); n++)
            zlib_dist_code[256 + dist++].code = (u8)code;
    }
    for (bits = 0; bits <= 15; bits++)
        bl_count[bits] = 0;
    n = 0;
    while (n <= 143)
        ct_len(static_ltree[n++]) = 8, bl_count[8]++;
    while (n <= 255)
        ct_len(static_ltree[n++]) = 9, bl_count[9]++;
    while (n <= 279)
        ct_len(static_ltree[n++]) = 7, bl_count[7]++;
    while (n <= 287)
        ct_len(static_ltree[n++]) = 8, bl_count[8]++;
    gen_codes(static_ltree, L_CODES + 1, bl_count);
    for (n = 0; n < D_CODES; n++) {
        ct_len(static_dtree[n]) = 5;
        ct_code(static_dtree[n]) = (u16)bi_reverse((u32)n, 5);
    }
    static_init_done = 1;
}

/* _tr_init @ 0x800AAB3C */
void _tr_init(internal_state *s)
{
    tr_static_init();
    s->compressed_len = 0;
    s->l_desc.dyn_tree = s->dyn_ltree;
    s->l_desc.stat_desc = &static_desc[0];
    s->d_desc.dyn_tree = s->dyn_dtree;
    s->d_desc.stat_desc = &static_desc[1];
    s->bl_desc.dyn_tree = s->bl_tree;
    s->bl_desc.stat_desc = &static_desc[2];
    s->bi_buf = 0;
    s->bi_valid = 0;
    s->last_eob_len = 8;
    init_block(s);
}

PPRet pp_thunk__tr_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    _tr_init((internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i));
    return r;
}
const PPPortInfo pp_info__tr_init = { "_tr_init", 0x800AAB3Cu, "i", 'v', 32, pp_thunk__tr_init, 'g' };
