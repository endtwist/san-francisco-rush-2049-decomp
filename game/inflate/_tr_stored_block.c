/*
 * _tr_stored_block — writes one stored (uncompressed) deflate block.
 *
 * Library: zlib _tr_stored_block (trees.c), with copy_block as a static helper
 * (bi_windup is the converted function, called directly).
 *
 * Sends the 3-bit block header (type 0 plus the eof bit), advances the
 * compressed length by the header padding and by stored_len + 4 bytes, then
 * byte-aligns the bit buffer and copies the length, its complement and the
 * raw bytes into the pending buffer.
 *
 * ROM: 0x800A8D9C (412 bytes)
 *
 * dc-direct: 0x800A8174=inflate/bi_windup.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

void _tr_stored_block(internal_state *s, const u8 *buf, u32 stored_len, s32 eof);
void bi_windup(internal_state *s);

/* zlib copy_block: byte-aligns the output and copies a block, with its length header when header is set */
static void copy_block(internal_state *s, const u8 *buf, u32 len, s32 header)
{
    bi_windup(s);
    s->last_eob_len = 8;
    if (header) {
        put_byte(s, (u8)((u16)len & 255));
        put_byte(s, (u8)((u16)len >> 8));
        put_byte(s, (u8)((u16)~len & 255));
        put_byte(s, (u8)((u16)~len >> 8));
    }
    while (len--)
        put_byte(s, *buf++);
}

/* _tr_stored_block @ 0x800A8D9C */
void _tr_stored_block(internal_state *s, const u8 *buf, u32 stored_len, s32 eof)
{
    send_bits(s, (STORED_BLOCK << 1) + eof, 3);
    s->compressed_len = (s->compressed_len + 3 + 7) & (u32)~7;
    s->compressed_len += (stored_len + 4) << 3;
    copy_block(s, buf, stored_len, 1);
}
