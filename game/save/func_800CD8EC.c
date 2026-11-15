/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800CD8EC   ROM addr : 0x800CD8EC   size: 372 bytes
 *   source   : cloud/work/ipa-groups/codex_records_a90/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_800CD8EC.c. */
#include "pp_rt.h"

void pp_func_800CD8EC(u32 handle, u8 mode);

/* func_800CD8EC @ 0x800CD8EC: mechanically ported by port.py */
void pp_func_800CD8EC(u32 handle, u8 mode)
{
    {
        u32 data = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/)));
        u32 record;
        if (((((((s32)(mode)) >= 0) && (((s32)(mode)) < 6))) || (((((s32)(mode)) >= 19) && (((s32)(mode)) < 25)))))
            {
                if ((((s32)(mode)) >= 19))
                    (record = (u32)(((u32)(((u32)(data) + (u32)((((s32)(mode)) * 96)) * 1u)) - (u32)(1108) * 1u)));
                else
                    (record = (u32)(((u32)(((u32)(data) + (u32)((((s32)(mode)) * 96)) * 1u)) + (u32)(140) * 1u)));
                pp_st_u32(((u32)(record)), pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(record) + (u32)(4) * 1u))), pp_ai((u32)(((u32)(92))))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)(record)))), pp_ai((u32)(96)));
            }
        else
            if (((((s32)(mode)) >= 6) && (((s32)(mode)) < 14)))
                {
                    (record = (u32)(((u32)(data) + (u32)((((s32)(mode)) * 12)) * 1u)));
                    pp_st_u32(((u32)((((u32)(record) + (u32)(1476) * 1u)))), pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(record) + (u32)(1480) * 1u))), pp_ai((u32)(((u32)(8))))));
                    pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(record) + (u32)(1476) * 1u)))))), pp_ai((u32)(12)));
                }
            else
                if (((((s32)(mode)) >= 14) && (((s32)(mode)) < 18)))
                    {
                        (record = (u32)(((u32)(data) + (u32)((((s32)(mode)) * 64)) * 1u)));
                        pp_st_u32(((u32)((((u32)(record) + (u32)(396) * 1u)))), pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(record) + (u32)(400) * 1u))), pp_ai((u32)(((u32)(60))))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(record) + (u32)(396) * 1u)))))), pp_ai((u32)(64)));
                    }
                else
                    {
                        (record = (u32)(((u32)(data) + (u32)((((s32)(mode)) * 24)) * 1u)));
                        pp_st_u32(((u32)((((u32)(record) + (u32)(1212) * 1u)))), pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(record) + (u32)(1216) * 1u))), pp_ai((u32)(((u32)(20))))));
                        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(record) + (u32)(1212) * 1u)))))), pp_ai((u32)(24)));
                    }
    }
}

PPRet pp_thunk_func_800CD8EC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CD8EC((u32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CD8EC = { "func_800CD8EC", 0x800CD8ECu, "ii", 'v', 32, pp_thunk_func_800CD8EC, 'g' };
