/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_mass_set
 *   ROM addr : 0x800A7AE4   size: 276 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/car_mass_set.c (byte-matched; lock src/blob/car_mass_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/car_mass_set.c (see docs/058). */
#include "pp_rt.h"

void pp_car_mass_set(s16 arg0, s16 arg1);

/* car_mass_set @ 0x800A7AE4: mechanically ported by port.py */
void pp_car_mass_set(s16 arg0, s16 arg1)
{
    {
        s16 temp_a0;
        s16 temp_v0;
        s16 temp_v0_2;
        s16 new_var;
        (temp_a0 = (s16)(arg0));
        (arg0 = (s16)(temp_a0));
        (temp_v0 = (s16)(((s16)pp_call_i(0x8009002Cu, "i", "func_8009002C", 1, pp_ai((u32)(temp_a0))))));
        if ((((((s32)(temp_v0)) == ((-1)))) || ((((s32)(temp_v0)) != ((s32)(arg1))))))
            {
                if ((((s32)(temp_v0)) >= 0))
                    {
                        (new_var = (s16)(((s16)(pp_ld_s16((((u32)((((u32)((((u32)((((u32)((((u32)((((u32)((0x8012E700u))))) + (u32)(((((s32)(arg0)) * 68))) * 1u))))))))) + (u32)(24) * 1u))))))))));
                        pp_st_s16((((u32)((((u32)((((u32)((((u32)((((u32)((((u32)((0x8012E700u))))) + (u32)(((((s32)(temp_v0)) * 68))) * 1u))))))))) + (u32)(22) * 1u))))), new_var);
                    }
                else
                    {
                        (arg0 = (s16)(arg0));
                        if ((((s32)(arg0)) == ((s32)(pp_ld_s16(0x8015B254u)))))
                            {
                                pp_st_s16(0x8015B254u, pp_ld_s16((((u32)((((u32)((((u32)((((u32)((((u32)((((u32)((0x8012E700u))))) + (u32)(((((s32)(arg0)) * 68))) * 1u))))))))) + (u32)(24) * 1u)))))));
                            }
                        else
                            {
                                (temp_v0_2 = (s16)(((s16)pp_call_i(0x8008FFD0u, "i", "func_8008FFD0", 1, pp_ai((u32)(arg0))))));
                                if ((((s32)(temp_v0_2)) >= 0))
                                    {
                                        pp_st_s16((((u32)((((u32)((((u32)((((u32)((((u32)((((u32)((0x8012E700u))))) + (u32)(((((s32)(temp_v0_2)) * 68))) * 1u))))))))) + (u32)(24) * 1u))))), ((s16)(pp_ld_s16((((u32)((((u32)((((u32)((((u32)((((u32)((((u32)((0x8012E700u))))) + (u32)(((((s32)(arg0)) * 68))) * 1u))))))))) + (u32)(24) * 1u)))))))));
                                    }
                            }
                    }
                pp_st_s16((((u32)((((u32)((((u32)((((u32)((((u32)((((u32)((0x8012E700u))))) + (u32)(((((s32)(arg0)) * 68))) * 1u))))))))) + (u32)(24) * 1u))))), ((s16)((-1))));
                pp_call_v(0x8008E19Cu, "ii", "render_mode_select", 2, pp_ai((u32)(arg0)), pp_ai((u32)(arg1)));
            }
    }
}

PPRet pp_thunk_car_mass_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_mass_set((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_mass_set = { "car_mass_set", 0x800A7AE4u, "ii", 'v', 32, pp_thunk_car_mass_set, 'g' };
