/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : billboard_render   ROM addr : 0x800F64D4   size: 976 bytes
 *   source   : cloud/work/ipa-groups/billboard_render/br.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/billboard_render.c. */
#include "pp_rt.h"

void pp_billboard_render(void);

/* billboard_render @ 0x800F64D4: mechanically ported by port.py */
void pp_billboard_render(void)
{
    {
        s32 i;
        s32 flag;
        if ((((s32)(pp_ld_s8(0x801148A4u))) == 0))
            {
                pp_call_v(0x800F5F90u, "", "track_texture_load", 0);
                pp_call_v(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(1)), pp_ai((u32)(0)));
                pp_call_v(0x800B55FCu, "i", "visual_objects_update", 1, pp_ai((u32)(0)));
            }
        if ((((s32)(pp_ld_s8(0x80157244u))) != 0))
            {
                pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(0)));
                return;
            }
        switch (pp_ld_s32(0x80140B20u))
            {
                case 1:
                    pp_call_v(0x800F2718u, "", "func_800F2718", 0);
                break;
                case 2:
                    for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                        {
                            if (((((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 4 /*Rec76.w4*/)) & ((u32)(3)))) != ((u32)(0))) || (((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0)) != 0)))
                                {
                                    pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 4 /*Rec76.w4*/)))));
                                    pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(3)));
                                }
                        }
                break;
                case 3:
                    (flag = (s32)(1));
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        if ((((s32)(pp_ld_s8((0x80143F18u + (u32)(i) * 1u)))) == 1))
                            {
                                pp_call_v(0x800F207Cu, "i", "func_800F207C", 1, pp_ai((u32)(i)));
                                (flag = (s32)(0));
                            }
                        else
                            if ((pp_ld_s32((0x80149418u + (u32)(i) * 4u)) != 0))
                                {
                                    pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai((u32)(pp_ld_s32((0x80149418u + (u32)(i) * 4u)))));
                                    pp_st_s32((0x80149418u + (u32)(i) * 4u), 0);
                                }
                    }
                if ((flag == 1))
                    {
                        if (((pp_ld_s32(0x8014A110u) == 2) && (pp_ld_s32(0x80140800u) != 0)))
                            {
                                pp_call_v(0x800A4AC4u, "i", "wheel_setup_initial", 1, pp_ai((u32)((((s32)(pp_ld_s8(0x8014978Cu))) + 139))));
                                pp_st_s32(0x801461A8u, ((s32)pp_call_i(0x800CC50Cu, "ii", "func_800CC50C", 2, pp_ai((u32)(pp_ld_s32(0x80140800u))), pp_ai((u32)(0x803BA7EBu)))));
                                pp_st_s32(0x80140800u, 0);
                                if ((((s32)(pp_ld_s8(0x801148E4u))) != 0))
                                    {
                                        pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(4)));
                                    }
                                else
                                    {
                                        pp_call_v(0x800CC040u, "iiii", "func_800CC040", 4, pp_ai((u32)(((s32)(pp_ld_s8(0x801460C0u))))), pp_ai((u32)(pp_ld_s32(0x8014A160u))), pp_ai((u32)(pp_ld_s32(0x801461A8u))), pp_ai((u32)(1)));
                                        pp_st_s32(0x801461A8u, 0);
                                        pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(5)));
                                    }
                            }
                        else
                            {
                                pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(5)));
                            }
                    }
                break;
                case 4:
                    pp_call_v(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(0)), pp_ai((u32)(0)));
                pp_call_v(0x800F1930u, "", "func_800F1930", 0);
                break;
                case 5:
                    if (((pp_ld_s32(0x8014A110u) != 2) && (((pp_ld_u32(0x8015694Cu) & ((u32)(12288)))) != ((u32)(0)))))
                        {
                            pp_call_v(0x800B5F88u, "i", "audio_doppler", 1, pp_ai((u32)(pp_ld_u32(0x8015694Cu))));
                            if ((((s32)(pp_ld_s8(0x801148D0u))) == 0))
                                pp_st_s8(0x801148D0u, ((s8)(1)));
                            else
                                pp_st_s8(0x801148D0u, ((s8)(0)));
                            pp_call_v(0x800F0914u, "", "func_800F0914", 0);
                            pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.e000000000000p+3f));
                        }
                    else
                        if (((((pp_ld_u32(0x8015694Cu) & ((u32)(3)))) != ((u32)(0))) || (((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0)) != 0)))
                            {
                                if ((((pp_ld_s32(0x8014A110u) != 2) && (((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0)) != 0)) && (((s32)(pp_ld_s8(0x801148D0u))) == 0)))
                                    {
                                        pp_st_s8(0x801148D0u, ((s8)(1)));
                                        pp_call_v(0x800F0914u, "", "func_800F0914", 0);
                                        pp_call_v(0x800014F0u, "f", "viScheduleTick", 1, pp_af(0x1.e000000000000p+3f));
                                    }
                                else
                                    {
                                        pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(pp_ld_u32(0x8015694Cu))));
                                        pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(0)));
                                    }
                            }
                break;
            }
    }
}

PPRet pp_thunk_billboard_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_billboard_render();
    return r;
}
const PPPortInfo pp_info_billboard_render = { "billboard_render", 0x800F64D4u, "", 'v', 32, pp_thunk_billboard_render, 'g' };
