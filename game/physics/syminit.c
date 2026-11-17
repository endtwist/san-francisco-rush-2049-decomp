/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : syminit
 *   ROM addr : 0x800D11BC   size: 140 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near-miss/syminit/base.c:syminit (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/physics/syminit.c. */
#include "pp_rt.h"

void pp_syminit(u32 arg0);

/* syminit @ 0x800D11BC: mechanically ported by port.py */
void pp_syminit(u32 arg0)
{
    {
        pp_call_v(0x800D1004u, "i", "initialize", 1, pp_ai(arg0));
        {
            f32 z = 0.0f;
            pp_st_f32(arg0 + 1824 * 1u, z);
            pp_st_f32(arg0 + 1828 * 1u, z);
            pp_st_f32(arg0 + 1832 * 1u, z);
            pp_st_f32(arg0 + 1836 * 1u, 1.0f);
            pp_st_s8(arg0 + 1840 * 1u, 1);
        }
        pp_call_v(0x800CF06Cu, "i", "road", 1, pp_ai(arg0));
        pp_call_v(0x800D0424u, "i", "positions", 1, pp_ai(arg0));
        pp_st_s16(arg0 + 2000 * 1u, (s16)pp_f2i_s32((pp_ld_f32(arg0 + 1032 * 1u) * pp_ld_f32(0x8012416Cu)) * pp_ld_f32(0x80124170u)));
    }
}

PPRet pp_thunk_syminit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_syminit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_syminit = { "syminit", 0x800D11BCu, "i", 'v', 32, pp_thunk_syminit, 'g' };
