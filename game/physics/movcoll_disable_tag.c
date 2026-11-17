/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : movcoll_disable_tag
 *   ROM addr : 0x800B2CB4   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B2CB4.c (byte-matched; lock src/blob/func_800B2CB4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/movcoll_disable_tag.c (see docs/058). */
#include "pp_rt.h"

void pp_movcoll_disable_tag(u32 id);

/* movcoll_disable_tag @ 0x800B2CB4: mechanically ported by port.py */
void pp_movcoll_disable_tag(u32 id)
{
    {
        s32 i;
        u32 p = pp_ld_u32(0x801525ECu);
        for (i = 0; i < pp_ld_u16(0x8015267Cu); i++, ({ u32 _o = p; p += 32u; _o; }))
            {
                if (pp_ld_u16(p + 0 /*.id*/) == id)
                    pp_st_u16(pp_ld_u32(0x801497F8u) + pp_ld_u16(p + 2 /*.slot*/) * 24u + 0 /*.mode*/, 15);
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
