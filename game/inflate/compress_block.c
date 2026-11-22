/*
 * compress_block — sends the buffered symbols of a block using given trees.
 *
 * Library: zlib compress_block (trees.c).
 *
 * For each of the last_lit buffered entries it writes the literal code when
 * the distance is 0, otherwise the length code with its extra bits and the
 * distance code with its extra bits, using ltree and dtree. Ends with the
 * end-of-block code and records its length in last_eob_len.
 *
 * ROM: 0x800A8284 (1268 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

void compress_block(internal_state *s, const ct_data_s *ltree, const ct_data_s *dtree);

/* compress_block @ 0x800A8284 */
void compress_block(internal_state *s, const ct_data_s *ltree, const ct_data_s *dtree)
{
    const u16 *d_buf = (const u16 *)s->d_buf;
    const u8 *l_buf = (const u8 *)s->l_buf;
    u32 dist;
    s32 lc;
    u32 lx = 0;
    u32 code;
    s32 extra;

    if (s->last_lit != 0) {
        do {
            dist = d_buf[lx];
            lc = l_buf[lx++];
            if (dist == 0) {
                send_code(s, lc, ltree);
            } else {
                code = zlib_length_code[lc].code;
                send_code(s, code + LITERALS + 1, ltree);
                extra = arr_8011E888[code];
                if (extra != 0) {
                    lc = lc - arr_80152578[code];
                    send_bits(s, lc, extra);
                }
                dist--;
                code = (u32)(dist < 256 ? (s32)zlib_dist_code[dist].code : (s32)zlib_dist_code[256 + (dist >> 7)].code);
                send_code(s, code, dtree);
                extra = arr_8011E8FC[code];
                if (extra != 0) {
                    dist = dist - (u32)arr_80152600[code];
                    send_bits(s, (s32)dist, extra);
                }
            }
        } while (lx < s->last_lit);
    }
    send_code(s, END_BLOCK, ltree);
    s->last_eob_len = ct_len(ltree[END_BLOCK]);
}
