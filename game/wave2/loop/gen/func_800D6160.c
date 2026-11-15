/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800D6160
 *   ROM addr : 0x800D6160   size: 304 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_mode_init_a18/group.c:func_800D6160 (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800D6160.c. */
#include "pp_rt.h"

void pp_func_800D6160(s32 mode);

/* func_800D6160 @ 0x800D6160: mechanically ported by port.py */
void pp_func_800D6160(s32 mode)
{
    {
        s32 selected;
        s8 level;
        u32 seed;
        f32 amount;
        (level = (s8)(pp_ld_s8(((u32)((((u32)(((u32)((0x80146108u)))) + (u32)((12)) * 1u)))))));
        if (level)
            {
                (selected = (s32)(pp_ld_s32((0x8010FFD4u + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
                if ((selected == (-1)))
                    {
                        do
                            {
                                (seed = (u32)(((((u32)(pp_ld_s32(0x8011735Cu))) * ((u32)(1103515245))) + ((u32)(12345)))));
                                pp_st_s32(0x8011735Cu, ((s32)(seed)));
                                (selected = (s32)(pp_f2i_s32((((((f32)(((((((s32)(seed)) >> 16)) & 32767)))) * 0x1.8000000000000p+3f) / 0x1.0000000000000p+15f)))));
                            }
                        while ((selected == 5));
                    }
                if (mode)
                    (amount = (f32)(0x1.0000000000000p+0f));
                else
                    (amount = (f32)(pp_ld_f32(0x801241A8u)));
                pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(level)) / 0x1.4000000000000p+3f)), pp_af(amount), pp_ai((u32)(((s8)(1)))), pp_ai((u32)(((s8)(0)))));
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)((0x80146108u)))) + (u32)((14)) * 1u))))))) == 12))
                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(selected)), pp_ai((u32)(1)));
                else
                    if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)((0x80146108u)))) + (u32)((14)) * 1u))))))) < 12))
                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)((0x80146108u)))) + (u32)((14)) * 1u))))))))), pp_ai((u32)(1)));
            }
    }
}

PPRet pp_thunk_func_800D6160(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D6160((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D6160 = { "func_800D6160", 0x800D6160u, "i", 'v', 32, pp_thunk_func_800D6160, 'g' };
