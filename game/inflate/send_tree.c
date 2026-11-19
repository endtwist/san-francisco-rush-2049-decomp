/*
 * send_tree — zlib send_tree: write a code-length tree in compressed form.
 *
 * Emits the code lengths of a literal or distance tree (symbols
 * 0..max_code) into the output bit buffer using the bit-length tree's
 * codes, with the same run grouping as scan_tree: short runs as plain
 * lengths, 16 plus 2 extra bits for a repeat of the previous length (3-6),
 * 17 plus 3 extra bits for 3-10 zeros and 18 plus 7 extra bits for 11-138
 * zeros. Each bit write flushes a 16-bit buffer into pending_buf a byte at
 * a time when it overflows.
 *
 * ROM: 0x800A8778 (1556 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "deflate_thunk.h"

#define REP_3_6 16
#define REPZ_3_10 17
#define REPZ_11_138 18

void send_tree(internal_state *s, const ct_data_s *tree, s32 max_code);

/* send_tree @ 0x800A8778 */
void send_tree(internal_state *s, const ct_data_s *tree, s32 max_code)
{
    s32 n;
    s32 prevlen = -1;
    s32 curlen;
    s32 nextlen = ct_len(tree[0]);
    s32 count = 0;
    s32 max_count = 7;
    s32 min_count = 4;

    if (nextlen == 0)
        max_count = 138, min_count = 3;

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = ct_len(tree[n + 1]);
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            do {
                send_code(s, curlen, s->bl_tree);
            } while (--count != 0);
        } else if (curlen != 0) {
            if (curlen != prevlen) {
                send_code(s, curlen, s->bl_tree);
                count--;
            }
            send_code(s, REP_3_6, s->bl_tree);
            send_bits(s, count - 3, 2);
        } else if (count <= 10) {
            send_code(s, REPZ_3_10, s->bl_tree);
            send_bits(s, count - 3, 3);
        } else {
            send_code(s, REPZ_11_138, s->bl_tree);
            send_bits(s, count - 11, 7);
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138, min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6, min_count = 3;
        } else {
            max_count = 7, min_count = 4;
        }
    }
}

PPRet pp_thunk_send_tree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);
    DflBind pend;

    dfl_bind(&pend, &s->pending_buf, DFL_BUF_WINDOW);
    send_tree(s, (const ct_data_s *)nat_ptr(a[1].v.i), (s32)a[2].v.i);
    dfl_restore(&pend);
    dfl_flush(&pend);
    return r;
}
const PPPortInfo pp_info_send_tree = { "send_tree", 0x800A8778u, "iii", 'v', 32, pp_thunk_send_tree, 'g' };
