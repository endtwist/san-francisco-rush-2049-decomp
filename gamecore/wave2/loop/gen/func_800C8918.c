/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800C8918
 *   ROM addr : 0x800C8918   size: 628 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w6c/func_800C8918/best.c:func_800C8918 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800C8918.c. */
#include "pp_rt.h"

void pp_func_800C8918(void);

/* func_800C8918 @ 0x800C8918: mechanically ported by port.py */
void pp_func_800C8918(void)
{
    {
        u32 m;
        u32 end;
        if (pp_ld_s8(0x8011023Cu))
            {
                if (pp_ld_u32(0x8011025Cu))
                    {
                        pp_call_v(0x800960D4u, "i", "audio_effect_process", 1, pp_ai((u32)(pp_ld_u32(0x8011025Cu))));
                        pp_st_u32(0x8011025Cu, ((u32)(0)));
                    }
                if (pp_ld_u32(0x80110260u))
                    {
                        pp_call_v(0x800960D4u, "i", "audio_effect_process", 1, pp_ai((u32)(pp_ld_u32(0x80110260u))));
                        pp_st_u32(0x80110260u, ((u32)(0)));
                    }
                pp_call_v(0x800C87F4u, "", "object_type1_create", 0);
                pp_call_v(0x800C878Cu, "", "object_type7_create", 0);
                (end = (u32)(0x801439D8u));
                do
                    {
                        (m = (u32)(((u32)(0x80142DD8u))));
                        do
                            {
                                if (pp_ld_s8((m + 3 /*ShutdownMsg.used*/)))
                                    {
                                        break;
                                    }
                                ({ u32 _o = m; m += 24u; _o; });
                            }
                        while ((m != ((u32)(end))));
                    }
                while ((m < ((u32)(end))));
                pp_st_s8(0x8011023Cu, ((s8)(0)));
                pp_call_v(0x800A4C54u, "", "init_wait_completion", 0);
                pp_call_v(0x800960D4u, "i", "audio_effect_process", 1, pp_ai((u32)(pp_ld_u32(0x80110244u))));
                pp_call_v(0x800960D4u, "i", "audio_effect_process", 1, pp_ai((u32)(pp_ld_u32(0x80110248u))));
                pp_call_v(0x800960D4u, "i", "audio_effect_process", 1, pp_ai((u32)(pp_ld_u32(0x80110270u))));
            }
    }
}

PPRet pp_thunk_func_800C8918(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C8918();
    return r;
}
const PPPortInfo pp_info_func_800C8918 = { "func_800C8918", 0x800C8918u, "", 'v', 32, pp_thunk_func_800C8918, 'g' };
