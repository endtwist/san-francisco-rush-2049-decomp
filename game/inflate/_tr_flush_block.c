/*
 * _tr_flush_block — ends the current deflate block and writes it out.
 *
 * Library: zlib _tr_flush_block (trees.c), with build_bl_tree and send_all_trees
 * as static helpers (init_block, build_tree, scan_tree, send_tree,
 * _tr_stored_block, compress_block and bi_windup are the converted functions,
 * called directly).
 *
 * At compression level above 0 it builds the literal, distance and
 * bit-length trees and compares the dynamic and static sizes; otherwise the
 * size is stored_len + 5. The block is written stored (when buf is set and
 * that is no larger), with the static trees, or with dynamic trees. Then it
 * resets the block counters, and for the final block pads the bit buffer to a
 * byte boundary. Returns the compressed length so far in bytes.
 *
 * ROM: 0x800A99C8 (1632 bytes)
 *
 * dc-direct: 0x800A81FC=inflate/init_block.c, 0x800A9390=inflate/build_tree.c, 0x800A9710=inflate/scan_tree.c, 0x800A8778=inflate/send_tree.c, 0x800A8D9C=inflate/_tr_stored_block.c, 0x800A8284=inflate/compress_block.c, 0x800A8174=inflate/bi_windup.c, 0x800A928C=inflate/pqdownheap.c, 0x800A9054=inflate/gen_bitlen.c, 0x800A8F64=inflate/gen_codes.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

u32 _tr_flush_block(internal_state *s, const u8 *buf, u32 stored_len, s32 eof);
void init_block(internal_state *s);
void build_tree(internal_state *s, tree_desc_s *desc);
void scan_tree(internal_state *s, ct_data_s *tree, s32 max_code);
void send_tree(internal_state *s, const ct_data_s *tree, s32 max_code);
void _tr_stored_block(internal_state *s, const u8 *buf, u32 stored_len, s32 eof);
void compress_block(internal_state *s, const ct_data_s *ltree, const ct_data_s *dtree);
void bi_windup(internal_state *s);

/* zlib build_bl_tree: the bit-length tree of the two dynamic trees; returns the index of the last bit-length code to send */
static s32 build_bl_tree(internal_state *s)
{
    s32 max_blindex;

    scan_tree(s, s->dyn_ltree, s->l_desc.max_code);
    scan_tree(s, s->dyn_dtree, s->d_desc.max_code);
    build_tree(s, &s->bl_desc);
    for (max_blindex = BL_CODES - 1; max_blindex >= 3; max_blindex--) {
        if (ct_len(s->bl_tree[zlib_bl_order[max_blindex].code_length_index]) != 0)
            break;
    }
    s->opt_len += (u32)(3 * (max_blindex + 1) + 5 + 5 + 4);
    return max_blindex;
}

/* zlib send_all_trees: the code counts, the bit-length code lengths and the literal and distance trees of a dynamic block */
static void send_all_trees(internal_state *s, s32 lcodes, s32 dcodes, s32 blcodes)
{
    s32 rank;

    send_bits(s, lcodes - 257, 5);
    send_bits(s, dcodes - 1, 5);
    send_bits(s, blcodes - 4, 4);
    for (rank = 0; rank < blcodes; rank++)
        send_bits(s, ct_len(s->bl_tree[zlib_bl_order[rank].code_length_index]), 3);
    send_tree(s, s->dyn_ltree, lcodes - 1);
    send_tree(s, s->dyn_dtree, dcodes - 1);
}

/* _tr_flush_block @ 0x800A99C8 */
u32 _tr_flush_block(internal_state *s, const u8 *buf, u32 stored_len, s32 eof)
{
    u32 opt_lenb;
    u32 static_lenb;
    s32 max_blindex = 0;

    if (s->level > 0) {
        build_tree(s, &s->l_desc);
        build_tree(s, &s->d_desc);
        max_blindex = build_bl_tree(s);
        opt_lenb = (s->opt_len + 3 + 7) >> 3;
        static_lenb = (s->static_len + 3 + 7) >> 3;
        if (static_lenb <= opt_lenb)
            opt_lenb = static_lenb;
    } else {
        opt_lenb = static_lenb = stored_len + 5;
    }

    if (stored_len + 4 <= opt_lenb && buf != NULL) {
        _tr_stored_block(s, buf, stored_len, eof);
    } else if (static_lenb == opt_lenb) {
        send_bits(s, (STATIC_TREES << 1) + eof, 3);
        compress_block(s, static_ltree, static_dtree);
        s->compressed_len += 3 + s->static_len;
    } else {
        send_bits(s, (DYN_TREES << 1) + eof, 3);
        send_all_trees(s, s->l_desc.max_code + 1, s->d_desc.max_code + 1, max_blindex + 1);
        compress_block(s, s->dyn_ltree, s->dyn_dtree);
        s->compressed_len += 3 + s->opt_len;
    }
    init_block(s);

    if (eof) {
        bi_windup(s);
        s->compressed_len += 7;
    }
    return s->compressed_len >> 3;
}

PPRet pp_thunk__tr_flush_block(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);
    u32 n = a[2].v.i > DFL_BUF_WINDOW ? DFL_BUF_WINDOW : a[2].v.i;     /* a perturbed length beyond the game's buffers: the case fails on its own */
    DflBind pend, lb, db;

    dfl_bind(&pend, &s->pending_buf, DFL_BUF_WINDOW);
    dfl_bind(&lb, &s->l_buf, DFL_BUF_WINDOW);
    dfl_bind16(&db, &s->d_buf, 2 * DFL_BUF_WINDOW);
    r.i = _tr_flush_block(s, a[1].v.i ? nat_bytes_view(a[1].v.i, n) : NULL, a[2].v.i, (s32)a[3].v.i);
    dfl_restore(&pend);
    dfl_restore(&lb);
    dfl_restore(&db);
    dfl_flush(&pend);
    dfl_flush(&lb);
    dfl_flush(&db);
    return r;
}
const PPPortInfo pp_info__tr_flush_block = { "_tr_flush_block", 0x800A99C8u, "iiii", 'i', 32, pp_thunk__tr_flush_block, 'g' };
