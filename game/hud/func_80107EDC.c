/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_80107EDC   ROM addr : 0x80107EDC   size: 632 bytes
 *   source   : cloud/work/ipa-groups/dynamic_difficulty/dd.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_80107EDC.c. */
#include "pp_rt.h"

s32 pp_func_80107EDC(s32 arg0);

/* func_80107EDC @ 0x80107EDC: mechanically ported by port.py */
s32 pp_func_80107EDC(s32 arg0)
{
    {
        s32 i;
        s32 x;
        s32 y;
        s32 slot;
        if (((((((pp_ld_u32(0x801174B4u) & ((u32)(8)))) || (!((pp_ld_u32(0x801174B4u) & ((u32)(4194304)))))) || (pp_ld_s32(0x8014A110u) == 1)) || (pp_ld_s32(0x8014A110u) == 5)) || (((s32)(pp_ld_s8(0x8016137Cu))) == 0)))
            {
                return 1;
            }
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0x0.0p+0f));
        pp_st_s32((0x80118E20u + (u32)(1) * 4u), 3);
        pp_st_s32((0x80118E20u + (u32)(0) * 4u), 1);
        if ((((s32)(pp_ld_s16(0x80151AD0u))) == 1))
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1)));
                (slot = (s32)(((s32)(((s8)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(11))))))));
                pp_call_v(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0)));
            }
        else
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1)));
                (slot = (s32)(((s32)(((s8)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)(12))))))));
                pp_call_v(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801461D0u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0)));
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x80151AD0u)))); (i++))
            {
                if ((((s32)(pp_ld_s16(0x80152734u))) == ((s32)(pp_ld_s8(((0x8014A250u + (u32)(i) * 2056u) + 2024 /*.side*/))))))
                    {
                        continue;
                    }
                if ((((s32)(pp_ld_s8(((0x80152818u + (u32)(i) * 952u) + 239 /*.state*/)))) == 1))
                    {
                        continue;
                    }
                (x = (s32)(pp_ld_s32((((0x80115DA8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(i) * 8u) + 0 /*.x*/))));
                (y = (s32)(pp_ld_s32((((0x80115DA8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(i) * 8u) + 4 /*.y*/))));
                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(0)));
                pp_call_v(0x800BE9E8u, "iiiii", "music_tempo_adjust", 5, pp_ai((u32)(((s16)((x + 1))))), pp_ai((u32)(((s16)((y + 1))))), pp_ai((u32)(pp_ld_s32((pp_ld_u32((0x8017A4E0u + 4 /*.song*/)) + 824 /*.tempo*/)))), pp_ai((u32)((((s32)(pp_ld_s8(((0x8014A250u + (u32)(i) * 2056u) + 2024 /*.side*/)))) + 1))), pp_ai((u32)(((s32)(pp_ld_s16(0x80152734u))))));
                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(1)));
                pp_call_v(0x800BE9E8u, "iiiii", "music_tempo_adjust", 5, pp_ai((u32)(((s16)(x)))), pp_ai((u32)(((s16)(y)))), pp_ai((u32)(pp_ld_s32((pp_ld_u32((0x8017A4E0u + 4 /*.song*/)) + 824 /*.tempo*/)))), pp_ai((u32)((((s32)(pp_ld_s8(((0x8014A250u + (u32)(i) * 2056u) + 2024 /*.side*/)))) + 1))), pp_ai((u32)(((s32)(pp_ld_s16(0x80152734u))))));
            }
        pp_st_s32((0x80118E20u + (u32)(1) * 4u), 3);
        pp_st_s32((0x80118E20u + (u32)(0) * 4u), 0);
        pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af((-0x1.0000000000000p+0f)));
        return 1;
    }
}

PPRet pp_thunk_func_80107EDC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80107EDC((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80107EDC = { "func_80107EDC", 0x80107EDCu, "i", 'i', 32, pp_thunk_func_80107EDC, 'g' };
