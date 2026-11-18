/*
 * controls_map_apply — loads each local player's control bindings from their saved configuration.
 *
 * For each of the num_humans player records (0x8014A118, 76 bytes) it picks a ten-byte configuration row: the default row
 * (0x8013C228) when mode is nonzero, else the player's row at 0x8013C068 + 10 * port. If the port's changed flag
 * (0x80139300[port]) is set it is cleared and the row is saved with profile_ctrl_config_set to the player's profile handle
 * (and to the per-port save slot 0x80146150 when there is no handle or mode is set). Finally each of the ten bindings of the
 * record (+0x18) is looked up from its configuration byte in the button table 0x801118E4.
 *
 * ROM: 0x800D7E88 (496 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_controls_map_apply(s32 mode);

void pp_controls_map_apply(s32 mode)
{
    {
        u32 record;
        u32 config;
        s32 i;
        if (LD(g_num_humans) > 0)
            {
                record = 0x8014A118u;
                do
                    {
                        if (mode)
                            config = 0x8013C228u;
                        else
                            config = 0x8013C068u + pp_ld_u8(record + 1 /*Player76.selector*/) * 10u + 0 /*Bindings10.values*/;
                        if (pp_ld_u8(record + 1 /*Player76.selector*/) != 5 && pp_ld_s8(0x80139300u + pp_ld_u8(record + 1 /*Player76.selector*/) * 1u))
                            {
                                pp_st_s8(0x80139300u + pp_ld_u8(record + 1 /*Player76.selector*/) * 1u, 0);
                                if (pp_ld_u32(record + 72 /*Player76.handle*/))
                                    profile_ctrl_config_set(pp_ld_u32(record + 72 /*Player76.handle*/), config);
                                if (!pp_ld_u32(record + 72 /*Player76.handle*/) || mode)
                                    profile_ctrl_config_set(0x80146150u + pp_ld_u8(record + 1 /*Player76.selector*/) * 4u, config);
                            }
                        for (i = 0; i < 10; i++)
                            pp_st_u32(record + 24 /*Player76.bindings*/ + (u32)i * 4u, LD(ctrl_button_table, pp_ld_s8(config + (u32)i * 1u), binding));
                    }
                while (({ u32 _o = record; record += 76u; record; }) < 0x8014A118u + (u32)(s32)LD(g_num_humans) * 76u);
            }
    }
}

PPRet pp_thunk_controls_map_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controls_map_apply((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_controls_map_apply = { "controls_map_apply", 0x800D7E88u, "i", 'v', 32, pp_thunk_controls_map_apply, 'g' };
