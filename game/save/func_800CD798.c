/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800CD798   ROM addr : 0x800CD798   size: 340 bytes
 *   source   : cloud/work/tiny_A80/func_800CD798.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_800CD798.c. */
#include "pp_rt.h"

void pp_func_800CD798(u32 handle, u8 mode);

/* func_800CD798 @ 0x800CD798: mechanically ported by port.py */
void pp_func_800CD798(u32 handle, u8 mode)
{
    {
        u32 data = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/)));
        u32 record;
        u32 hash;
        if (((((((s32)(mode)) >= 0) && (((s32)(mode)) < 6))) || (((((s32)(mode)) >= 19) && (((s32)(mode)) < 25)))))
            {
                if ((((s32)(mode)) >= 19))
                    (mode = (u8)((s32)mode - (s32)(19)));
                (record = (u32)(((u32)(data) + (u32)((((s32)(mode)) * 96)) * 1u)));
                pp_st_u32(((u32)((((u32)(record) + (u32)(140) * 1u)))), pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(record) + (u32)(144) * 1u))), pp_ai((u32)(((u32)(92))))));
                (hash = (u32)(((u32)((((u32)(record) + (u32)(140) * 1u))))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(hash)), pp_ai((u32)(1)));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(((u32)(hash))) + (u32)(92) * 1u)))))), pp_ai((u32)(2)));
                (hash = (u32)(((u32)((((u32)(record) + (u32)(716) * 1u))))));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(hash)), pp_ai((u32)(1)));
                pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(((u32)(hash))) + (u32)(92) * 1u)))))), pp_ai((u32)(2)));
            }
        else
            if (((((s32)(mode)) >= 14) && (((s32)(mode)) < 18)))
                {
                    (record = (u32)(((u32)(data) + (u32)((((s32)(mode)) * 64)) * 1u)));
                    pp_st_u32(((u32)((((u32)(record) + (u32)(396) * 1u)))), pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(((u32)(record) + (u32)(400) * 1u))), pp_ai((u32)(((u32)(60))))));
                    (hash = (u32)(((u32)((((u32)(record) + (u32)(396) * 1u))))));
                    pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(hash)), pp_ai((u32)(1)));
                    pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(pp_ld_u32((pp_ld_u32((handle + 0 /*Handle.object*/)) + 8 /*Object.lookup*/)))), pp_ai((u32)(((u32)((((u32)(((u32)(hash))) + (u32)(60) * 1u)))))), pp_ai((u32)(2)));
                }
    }
}

PPRet pp_thunk_func_800CD798(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CD798((u32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CD798 = { "func_800CD798", 0x800CD798u, "ii", 'v', 32, pp_thunk_func_800CD798, 'g' };
