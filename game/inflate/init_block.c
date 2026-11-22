/*
 * init_block — zlib init_block: reset the symbol statistics for a new block.
 *
 * Zeroes the frequency counts of the literal/length tree (286 entries), the
 * distance tree (30) and the bit-length tree (19), sets the end-of-block
 * symbol (256) to a frequency of 1, and clears opt_len, static_len,
 * last_lit and matches.
 *
 * ROM: 0x800A81FC (136 bytes)
 *
 * dc-const: 804204F0=DEADBEEF,804209E4=DEADBEEF,80420AAC=DEADBEEF   (sentinels one node past each tree: an overrun is a stray write)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "deflate_native.h"
#include "native/nat.h"

void init_block(internal_state *s);

/* init_block @ 0x800A81FC */
void init_block(internal_state *s)
{
    s32 n;

    for (n = 0; n < L_CODES; n++)
        s->dyn_ltree[n].freq = 0;
    for (n = 0; n < D_CODES; n++)
        s->dyn_dtree[n].freq = 0;
    for (n = 0; n < BL_CODES; n++)
        s->bl_tree[n].freq = 0;
    s->dyn_ltree[END_BLOCK].freq = 1;
    s->opt_len = s->static_len = 0;
    s->last_lit = s->matches = 0;
}

PPRet pp_thunk_init_block(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    init_block((internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_init_block = { "init_block", 0x800A81FCu, "i", 'v', 32, pp_thunk_init_block, 'g' };
