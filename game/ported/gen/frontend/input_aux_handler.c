/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : input_aux_handler
 *   ROM addr : 0x800FD238   size: 484 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_input_aux/group.c (byte-matched; lock src/blob/groups/codex_input_aux/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/input_aux_handler.c (see docs/058). */
#include "pp_rt.h"

void pp_input_aux_handler(void);

/* input_aux_handler @ 0x800FD238: mechanically ported by port.py */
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

PPRet pp_thunk_input_aux_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_aux_handler();
    return r;
}
const PPPortInfo pp_info_input_aux_handler = { "input_aux_handler", 0x800FD238u, "", 'v', 32, pp_thunk_input_aux_handler, 'g' };
