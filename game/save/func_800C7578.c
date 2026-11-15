/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800C7578   ROM addr : 0x800C7578   size: 148 bytes
 *   source   : cloud/work/ipa-groups/codex_checksum_a17/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_800C7578.c. */
#include "pp_rt.h"

void pp_func_800C7578(u32 obj, u8 index, u8 field, s8 value);

/* func_800C7578 @ 0x800C7578: mechanically ported by port.py */
void pp_func_800C7578(u32 obj, u8 index, u8 field, s8 value)
{
    {
        u32 base = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(obj))) + (u32)((0)) * 1u)))))))) + (u32)((44)) * 1u)))))))) + (u32)((0)) * 1u))))));
        if ((((s32)(((s8)(pp_ld_u8((base + (u32)((((((s32)(index)) * 16) + ((s32)(field))) + 1860)) * 1u)))))) != ((s32)(value))))
            {
                pp_st_u8((base + (u32)((((((s32)(index)) * 16) + ((s32)(field))) + 1860)) * 1u), ((u8)(value)));
                pp_st_u32(((u32)((((u32)(((u32)((((u32)(base) + (u32)((((s32)(index)) * 16)) * 1u))))) + (u32)((1856)) * 1u)))), pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(((u32)(base) + (u32)((((s32)(index)) * 16)) * 1u)) + (u32)(1860) * 1u))), pp_ai((u32)(((u32)(12))))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(((u32)((((u32)(((u32)(obj))) + (u32)((0)) * 1u)))))))) + (u32)((8)) * 1u))))))), pp_ai((u32)(((u32)(((u32)(((u32)(base) + (u32)((((s32)(index)) * 16)) * 1u)) + (u32)(1856) * 1u))))), pp_ai((u32)(16)));
            }
    }
}

PPRet pp_thunk_func_800C7578(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C7578((u32)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (s8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C7578 = { "func_800C7578", 0x800C7578u, "iiii", 'v', 32, pp_thunk_func_800C7578, 'g' };
