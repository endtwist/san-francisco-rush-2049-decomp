/*
 * bi_windup — flushes the bit buffer to a byte boundary.
 *
 * Library: zlib bi_windup (trees.c). Writes the two bytes of bi_buf when more
 * than 8 bits are valid, one byte when 1-8 are, then clears bi_buf and
 * bi_valid.
 *
 * ROM: 0x800A8174 (136 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

void bi_windup(internal_state *s);

/* bi_windup @ 0x800A8174 */
void bi_windup(internal_state *s)
{
    u8 *pending_buf = (u8 *)s->pending_buf;

    if (s->bi_valid > 8) {
        pending_buf[s->pending++] = (u8)(s->bi_buf & 0xFF);
        pending_buf[s->pending++] = (u8)(s->bi_buf >> 8);
    } else if (s->bi_valid > 0) {
        pending_buf[s->pending++] = (u8)s->bi_buf;
    }
    s->bi_buf = 0;
    s->bi_valid = 0;
}
