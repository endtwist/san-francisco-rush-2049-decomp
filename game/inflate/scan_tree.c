/*
 * scan_tree — zlib scan_tree: count code-length run symbols for bl_tree.
 *
 * Scans the code lengths of a literal or distance tree (symbols 0..max_code)
 * and adds to the bit-length tree's frequencies the symbols send_tree will
 * emit: the length itself for short runs, 16 for a repeat of the previous
 * length (3-6 times), 17 for 3-10 zeros and 18 for 11-138 zeros. A
 * sentinel length of 0xFFFF is stored after max_code to end the last run.
 *
 * ROM: 0x800A9710 (688 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "deflate_native.h"
#include "native/nat.h"

void scan_tree(internal_state *s, ct_data_s *tree, s32 max_code);

/* scan_tree @ 0x800A9710 */
void scan_tree(internal_state *s, ct_data_s *tree, s32 max_code)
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
    ct_len(tree[max_code + 1]) = 0xFFFF;

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = ct_len(tree[n + 1]);
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            s->bl_tree[curlen].freq = (u16)(s->bl_tree[curlen].freq + count);
        } else if (curlen != 0) {
            if (curlen != prevlen)
                s->bl_tree[curlen].freq++;
            s->bl_tree[16].freq++;
        } else if (count <= 10) {
            s->bl_tree[17].freq++;
        } else {
            s->bl_tree[18].freq++;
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

PPRet pp_thunk_scan_tree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    scan_tree((internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i), (ct_data_s *)nat_ptr(a[1].v.i), (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scan_tree = { "scan_tree", 0x800A9710u, "iii", 'v', 32, pp_thunk_scan_tree, 'g' };
