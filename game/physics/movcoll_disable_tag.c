/*
 * movcoll_disable_tag — switches off the moving-collision faces that carry a tag.
 *
 * Walks the moving-collision item table (word at 0x801525EC, 32-byte items, count
 * at 0x8015267C) and, for each item whose id equals the argument, sets the mode
 * halfword of its output record (word at 0x801497F8, 24 bytes per record, +0) to
 * 15.
 *
 * ROM: 0x800B2CB4 (108 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_movcoll_disable_tag(u32 id);

void pp_movcoll_disable_tag(u32 id)
{
    {
        s32 i;
        u32 p = LD(movcoll_items);
        for (i = 0; i < LD(movcoll_item_count); i++, ({ u32 _o = p; p += 32u; _o; }))
            {
                if (pp_ld_u16(p + 0 /*.id*/) == id)
                    pp_st_u16(LD(g_g_polys) + pp_ld_u16(p + 2 /*.slot*/) * 24u + 0 /*.mode*/, 15);
            }
    }
}

PPRet pp_thunk_movcoll_disable_tag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_movcoll_disable_tag(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_disable_tag = { "movcoll_disable_tag", 0x800B2CB4u, "i", 'v', 32, pp_thunk_movcoll_disable_tag, 'g' };
