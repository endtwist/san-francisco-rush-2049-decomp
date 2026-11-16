/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_race_setup
 *   ROM addr : 0x800F8D9C   size: 244 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_race_setup.c (byte-matched; lock src/blob/camera_race_setup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_race_setup.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_race_setup(void);

/* camera_race_setup @ 0x800F8D9C: mechanically ported by port.py */
void pp_camera_race_setup(void)
{
    {
        s16 temp_s0;
        s16 var_s2;
        u32 temp_s1;
        u32 temp_v0;
        (var_s2 = (s16)(((s16)(0))));
        if ((((s32)(((s8)(pp_ld_u8(0x80152744u))))) > 0))
            {
                do
                    {
                        (temp_s0 = (s16)(pp_ld_s16(((u32)((((u32)(((u32)(((((u32)((((u32)(((u32)(0x8014A250u))) + (u32)(((((s32)(var_s2)) * 2056))) * 1u))))))))) + (u32)((1990)) * 1u)))))));
                        (temp_s1 = (u32)(((u32)(((u32)((((u32)(((u32)(0x801439F8u))) + (u32)(((s32)(temp_s0))) * 1u))))))));
                        (temp_v0 = (u32)(((u32)(((u32)((((u32)(((u32)(0x8014A250u))) + (u32)(((((s32)(temp_s0)) * 2056))) * 1u))))))));
                        if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((2013)) * 1u))))))) != 0))
                            {
                                if ((((s32)(pp_ld_s8(temp_s1))) == 0))
                                    {
                                        pp_call_v(0x800B200Cu, "iii", "music_tempo_set", 3, pp_ai((u32)(temp_s0)), pp_ai((u32)(pp_ld_u8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u))))))), pp_ai((u32)(1)));
                                    }
                                pp_st_s8(temp_s1, ((s8)(1)));
                                pp_call_v(0x800B0180u, "i", "cpak_read", 1, pp_ai((u32)(temp_s0)));
                            }
                        (var_s2 = (s16)((s32)var_s2 + (s32)(1)));
                    }
                while ((((s32)(var_s2)) < ((s32)(((s8)(pp_ld_u8(0x80152744u)))))));
            }
    }
}

PPRet pp_thunk_camera_race_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_race_setup();
    return r;
}
const PPPortInfo pp_info_camera_race_setup = { "camera_race_setup", 0x800F8D9Cu, "", 'v', 32, pp_thunk_camera_race_setup, 'g' };
