/* OVERRIDE — wave2/loop (cleanup lane C1, docs/122).
 *   function : func_800C8918   ROM addr 0x800C8918   size 628 bytes
 *   source   : the generated port (gen/func_800C8918.c: SFRush2049-decomp attempt candidate
 *              frontier/w6c/func_800C8918/best.c, sliced, port.py 1.1), moved here unchanged except:
 *   fix      : the pool scan 0x800C8A78..0x800C8AA4 restarts while a shutdown-message slot
 *              (0x80142DD8 + 24 k, +3 != 0) is still in use: a busy-wait that only the audio
 *              thread ends (it frees the two messages this function just posted). The generated
 *              loop never yielded, so the threaded game would spin forever there; it now calls
 *              pp_spin() once per restart (pp_rt.h, as func_800E7038 / wheel_params_set /
 *              init_wait_completion). Tested with the oracle's spin= (docs/118).
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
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
                        if (m < end) pp_spin();   /* ROM 0x800C8AA4 restart: a slot still in use (C1, docs/122) */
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
