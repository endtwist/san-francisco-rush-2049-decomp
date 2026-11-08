/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_counter_increment
 *   ROM addr : 0x800E7980   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/codex_pointer_counters_a19/group.c (byte-matched; lock src/blob/groups/codex_pointer_counters_a19/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/object_counter_increment.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80095F8C(u32 arg0);
void pp_object_counter_increment(u32 address);

static /* func_80095F8C @ 0x80095F8C: mechanically ported by port.py */
u32 pp_func_80095F8C(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        (var_v0 = (s32)(pp_ld_s32(0x801527C8u)));
        (var_v1 = (s32)(0));
        if ((var_v0 != 0))
            {
                do
                    {
                        if ((((arg0 >= ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((8)) * 1u))))))))) && ((arg0 < ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((16)) * 1u)))))))))))
                            {
                                (var_v1 = (s32)(var_v0));
                            }
                        (var_v0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_v0))) + (u32)((4)) * 1u)))))));
                    }
                while ((var_v0 != 0));
            }
        return ((u32)(var_v1));
    }
}

/* object_counter_increment @ 0x800E7980: mechanically ported by port.py */
void pp_object_counter_increment(u32 address)
{
    {
        u32 owner;
        u32 block;
        s32 count;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        (owner = (u32)(pp_func_80095F8C(address)));
        (block = (u32)(pp_call_i(0x80095EF4u, "iii", "func_80095EF4", 3, pp_ai((u32)(owner)), pp_ai((u32)(address)), pp_ai((u32)(0)))));
        (count = (s32)(((s32)(pp_ld_u8(((u32)((((u32)(((u32)(block))) + (u32)((22)) * 1u)))))))));
        if ((count < 255))
            pp_st_u8(((u32)((((u32)(((u32)(block))) + (u32)((22)) * 1u)))), ((u8)((count + 1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_object_counter_increment(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_counter_increment((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_object_counter_increment = { "object_counter_increment", 0x800E7980u, "i", 'v', 32, pp_thunk_object_counter_increment, 'g' };
