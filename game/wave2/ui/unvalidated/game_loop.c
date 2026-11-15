/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : game_loop
 *   ROM addr : 0x800FD464   size: 704 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/codex_input_aux/group.c : game_loop (draft_c, whole)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_input_aux_handler(void);
s32 pp_game_loop(void);

static /* input_aux_handler @ 0x800FD238: mechanically ported by port.py */
void pp_input_aux_handler(void)
{
    {
        if ((pp_ld_s32(0x801174B4u) & 2))
            {
                ((s32)pp_call_i(0x8039A2A0u, "", "func_8039a2a0", 0));
            }
        else
            if ((pp_ld_s32(0x801174B4u) & 1073741824))
                {
                    ((s32)pp_call_i(0x8038A400u, "", "func_8038a400", 0));
                }
            else
                if ((pp_ld_s32(0x801174B4u) & 4))
                    {
                        ((s32)pp_call_i(0x8038F454u, "", "func_8038f454", 0));
                    }
                else
                    if ((pp_ld_s32(0x801174B4u) & 8))
                        {
                            pp_call_v(0x800FD024u, "", "debug_collision", 0);
                        }
                    else
                        if ((pp_ld_s32(0x801174B4u) & 16))
                            {
                                pp_st_s8(0x80140A04u, ((s8)(0)));
                                pp_call_v(0x800965BCu, "i", "entity_render_mode", 1, pp_ai((u32)(((s32)pp_call_i(0x80097694u, "ii", "func_80097694", 2, pp_ai((u32)(54)), pp_ai((u32)(((s8)((-1))))))))));
                                ((s32)pp_call_i(0x80390418u, "", "func_80390418", 0));
                            }
                        else
                            if ((pp_ld_s32(0x801174B4u) & 8192))
                                {
                                    ((s32)pp_call_i(0x80394058u, "", "func_80394058", 0));
                                }
                            else
                                {
                                    if ((pp_ld_s32(0x801174B4u) & 32))
                                        {
                                            ((s32)pp_call_i(0x8039842Cu, "", "func_8039842c", 0));
                                        }
                                    else
                                        if ((pp_ld_s32(0x801174B4u) & 64))
                                            {
                                                ((s32)pp_call_i(0x80399D10u, "", "func_80399d10", 0));
                                            }
                                        else
                                            if ((pp_ld_s32(0x801174B4u) & 16384))
                                                {
                                                    ((s32)pp_call_i(0x8039C140u, "", "func_8039c140", 0));
                                                }
                                            else
                                                if ((pp_ld_s32(0x801174B4u) & 128))
                                                    {
                                                        ((s32)pp_call_i(0x8038E5DCu, "", "func_8038e5dc", 0));
                                                    }
                                                else
                                                    if ((pp_ld_s32(0x801174B4u) & 256))
                                                        {
                                                            ((s32)pp_call_i(0x803A1EACu, "", "func_803a1eac", 0));
                                                        }
                                                    else
                                                        if ((pp_ld_s32(0x801174B4u) & 512))
                                                            {
                                                                ((s32)pp_call_i(0x800DB1E0u, "", "func_800DB1E0", 0));
                                                            }
                                                        else
                                                            if ((pp_ld_s32(0x801174B4u) & 1024))
                                                                {
                                                                    pp_call_v(0x800D91A0u, "", "func_800D91A0", 0);
                                                                }
                                                            else
                                                                if ((pp_ld_s32(0x801174B4u) & 2048))
                                                                    {
                                                                        pp_call_v(0x800D7634u, "", "func_800D7634", 0);
                                                                    }
                                                                else
                                                                    if ((pp_ld_s32(0x801174B4u) & 4096))
                                                                        {
                                                                            pp_call_v(0x800B8C14u, "", "physics_sym", 0);
                                                                        }
                                                                    else
                                                                        if ((pp_ld_s32(0x801174B4u) & 67108864))
                                                                            {
                                                                                ((s32)pp_call_i(0x803990D0u, "", "func_803990d0", 0));
                                                                            }
                                                                        else
                                                                            if ((pp_ld_s32(0x801174B4u) & 134217728))
                                                                                {
                                                                                    ((s32)pp_call_i(0x8039C910u, "", "func_8039c910", 0));
                                                                                }
                                }
        pp_call_v(0x800FC9F8u, "", "func_800FC9F8", 0);
        pp_call_v(0x800C813Cu, "ii", "func_800C813C", 2, pp_ai((u32)(0)), pp_ai((u32)(0)));
    }
}

/* game_loop @ 0x800FD464: mechanically ported by port.py */
s32 pp_game_loop(void)
{
    {
        s32 result = (s32)(0);
        f32 elapsed;
        if ((!pp_ld_u8(0x801146ECu)))
            {
                pp_st_s32(0x80142AFCu, 0);
                pp_st_u8(0x801146ECu, ((u8)(1)));
            }
        if ((pp_ld_s32(0x801174B4u) == pp_ld_s32(0x801174B8u)))
            {
                pp_call_v(0x800C9AE0u, "", "game_mode_handler", 0);
            }
        else
            {
                while (pp_ld_s16(0x8002EB70u))
                    {
                    }
                pp_st_s32(0x80149438u, 0);
                pp_call_v(0x800EDDC0u, "", "attract_or_transition", 0);
                pp_st_s32(0x801497F4u, ((s32)(pp_ld_u32(0x801497C8u))));
                pp_call_v(0x800C997Cu, "", "process_inputs", 0);
            }
        (elapsed = (f32)((((f32)(((((u32)(pp_ld_s32(0x8002EB64u))) - ((u32)(pp_ld_s32(0x80111958u))))))) * pp_ld_f32(0x8002AFB8u))));
        if (((elapsed > 0x1.2c00000000000p+8f) && (!((pp_ld_s32(0x801174B4u) & 1073741839)))))
            {
                if ((!pp_ld_s32(0x801146E8u)))
                    pp_st_s32(0x801146E8u, ((s32)(pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((u32)(0x801146C4u)))), pp_ai((u32)(((s16)(1))))))));
            }
        else
            if (pp_ld_s32(0x801146E8u))
                {
                    pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_s32(0x801146E8u))));
                    pp_st_s32(0x801146E8u, 0);
                }
        pp_call_v(0x800CA3B4u, "", "playgame_state_change", 0);
        if ((pp_ld_s32(0x801174B4u) & 2080636926))
            pp_input_aux_handler();
        if ((pp_ld_s32(0x801174B4u) & 6291456))
            {
                pp_call_v(0x800DB81Cu, "", "RaceStateMachine_Update", 0);
                if (pp_ld_s32(0x801170FCu))
                    {
                        pp_call_v(0x800F733Cu, "", "UpdateActiveObjects", 0);
                        ((s32)pp_call_i(0x800B0868u, "", "PhysicsObjectList_Update", 0));
                        pp_call_v(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
                        pp_call_v(0x800A04C4u, "i", "Input_ProcessGameplayPad", 1, pp_ai((u32)(0)));
                        return 1;
                    }
            }
        if ((pp_ld_s32(0x801174B4u) & 66846720))
            pp_call_v(0x800FBF88u, "", "countdown", 0);
        if ((pp_ld_s32(0x801174B4u) == pp_ld_s32(0x801174B8u)))
            {
                pp_call_v(0x800FBC30u, "", "countdown_handler", 0);
                pp_call_v(0x800F733Cu, "", "UpdateActiveObjects", 0);
                ((s32)pp_call_i(0x800B0868u, "", "PhysicsObjectList_Update", 0));
                pp_call_v(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
                pp_call_v(0x800A04C4u, "i", "Input_ProcessGameplayPad", 1, pp_ai((u32)(0)));
                (result = (s32)(1));
            }
        ({ u32 _t1 = 0x80142AFCu; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
        return result;
    }
}

PPRet pp_thunk_game_loop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_game_loop();
    return r;
}
const PPPortInfo pp_info_game_loop = { "game_loop", 0x800FD464u, "", 'i', 32, pp_thunk_game_loop, 'g' };
