/*
 * _tr_stored_block — writes one stored (uncompressed) deflate block.
 *
 * Library: zlib _tr_stored_block (trees.c), with bi_windup and copy_block as
 * static helpers.
 *
 * Sends the 3-bit block header (type 0 plus the eof bit), advances the
 * compressed length by the header padding and by stored_len + 4 bytes, then
 * byte-aligns the bit buffer and copies the length, its complement and the
 * raw bytes into the pending buffer.
 *
 * ROM: 0x800A8D9C (412 bytes)
 */
#include "pp_rt.h"

void pp__tr_stored_block(u32 s, u32 buf, u32 stored_len, s32 eof);
static void pp_bi_windup(u32 s);
static void pp_copy_block(u32 s, u32 buf, u32 len, s32 header);

void pp__tr_stored_block(u32 s, u32 buf, u32 stored_len, s32 eof)
{
    {
        {
            s32 len = 3;
            if (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) > (s32)(8 * 2 * 1u) - len)
                {
                    s32 val = (0 << 1) + eof;
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (val << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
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
                    pp_st_s32(s + 5796 /*internal_state.bi_valid*/, (s32)((u32)pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + ((u32)len - 8 * 2 * 1u)));
                }
            else
                {
                    pp_st_u16(s + 5792 /*internal_state.bi_buf*/, (u16)(pp_ld_u16(s + 5792 /*internal_state.bi_buf*/) | (((0 << 1) + eof) << (pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) & 31))));
                    pp_st_s32(s + 5796 /*internal_state.bi_valid*/, pp_ld_s32(s + 5796 /*internal_state.bi_valid*/) + len);
                }
        }
        ;
        pp_st_u32(s + 5780 /*internal_state.compressed_len*/, (pp_ld_u32(s + 5780 /*internal_state.compressed_len*/) + 3 + 7) & (u32)~7);
        pp_st_u32(s + 5780 /*internal_state.compressed_len*/, pp_ld_u32(s + 5780 /*internal_state.compressed_len*/) + ((stored_len + 4) << 3));
        pp_copy_block(s, buf, stored_len, 1);
    }
}

PPRet pp_thunk__tr_stored_block(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp__tr_stored_block(a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info__tr_stored_block = { "_tr_stored_block", 0x800A8D9Cu, "iiii", 'v', 32, pp_thunk__tr_stored_block, 'g' };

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
