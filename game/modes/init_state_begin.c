/*
 * init_state_begin — loads the race options into the game's working variables for the new game mode.
 *
 * Outside attract mode (game state bit 8) it first writes the 21 user option bytes
 * (table at 0x80146108) into the profile of each local player. It then copies the
 * common options into their working variables (volume and display options among them)
 * and applies the settings of the current game mode (0x8014A110, modes 0 to 6): total
 * laps, the opponent count, mirror mode, the weapons and damage switches, difficulty
 * (diff), the elimination rule and so on. Some of those come from the options
 * table, some are fixed per mode and in mode 3 they come from the circuit session
 * and the player's profile. In attract mode the settings are fixed demo values (3 laps
 * and so on). Finally, for game states whose bits are in the mask 0x7BF0FFFE, the two
 * switches at 0x80140A04 and 0x8013F1D9 are cleared.
 *
 * ROM: 0x800C9BE0 (1816 bytes)
 */
#include "pp_rt.h"

void pp_init_state_begin(void);

/* init_state_begin @ 0x800C9BE0 */
void pp_init_state_begin(void)
{
    {
        s32 i;
        s32 setting;
        s8 configuration_mode;
        u32 options;
        u32 player;
        if (!(pp_ld_u32(0x801174B4u) & 8))
            {
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        if (pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*InputRecord.player*/) != 0)
                            {
                                for (setting = 0; setting < 21; setting++)
                                    {
                                        pp_call_v(0x800B4818u, "iii", "profile_option_set", 3, pp_ai(pp_ld_u32(0x8014A118u + (u32)i * 76u + 72 /*InputRecord.player*/)), pp_ai((u8)setting), pp_ai((u32)pp_ld_s8(0x80146108u + (u32)setting * 1u)));
                                    }
                            }
                    }
            }
        pp_st_s8(0x80156BDCu, pp_ld_s8(0x80146108u + 0 * 1u));
        pp_st_s8(0x80156CE8u, pp_ld_s8(0x80146108u + 1 * 1u));
        pp_st_s8(0x8015723Cu, pp_ld_s8(0x80146108u + 2 * 1u));
        pp_st_s8(0x8015B24Cu, pp_ld_s8(0x80146108u + 3 * 1u));
        pp_st_s8(0x8015B25Cu, pp_ld_s8(0x80146108u + 4 * 1u));
        pp_st_s8(0x8015F72Cu, pp_ld_s8(0x80146108u + 5 * 1u));
        pp_st_s8(0x8016137Cu, pp_ld_s8(0x80146108u + 7 * 1u));
        pp_st_s8(0x80161394u, pp_ld_s8(0x80146108u + 8 * 1u));
        pp_st_s8(0x801613AAu, pp_ld_s8(0x80146108u + 9 * 1u));
        pp_st_s8(0x801613A8u, pp_ld_s8(0x80146108u + 10 * 1u));
        pp_st_s8(0x801613A0u, pp_ld_s8(0x80146108u + 18 * 1u));
        if (pp_ld_u32(0x801174B4u) & 8)
            {
                pp_st_s16(0x80152734u, 3);
                pp_st_s16(0x80142724u, 6);
                pp_st_s8(0x80152570u, 0);
                pp_st_s8(0x80140A04u, 0);
                pp_st_s8(0x8013F1D9u, 0);
                pp_st_s8(0x8013F1D8u, 0);
                pp_st_s8(0x80142726u, 0);
                pp_st_s8(0x801543C8u, 1);
                pp_st_s8(0x80152030u, 2);
                pp_st_s8(0x80150EFCu, 2);
                pp_st_s8(0x80142760u, 0);
            }
        else
            {
                switch (pp_ld_s32(0x8014A110u))
                    {
                        case 0:
                            pp_st_s16(0x80152734u, pp_ld_s8(0x80146108u + 21 * 1u));
                        pp_st_s16(0x80142724u, pp_ld_s8(0x80146108u + 22 * 1u));
                        if (pp_ld_s16(0x8014A108u) >= 3)
                            pp_st_s16(0x80142724u, 0);
                        pp_st_s8(0x80152570u, pp_ld_s8(0x80146108u + 27 * 1u));
                        configuration_mode = pp_ld_s8(0x80146108u + 28 * 1u);
                        pp_st_s8(0x80140A04u, (s8)(configuration_mode > 0));
                        pp_st_s8(0x8013F1D9u, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, pp_ld_s8(0x80146108u + 23 * 1u));
                        pp_st_s8(0x80152030u, pp_ld_s8(0x80146108u + 24 * 1u));
                        pp_st_s8(0x80150EFCu, pp_ld_s8(0x80146108u + 26 * 1u));
                        pp_st_s8(0x80142760u, pp_ld_s8(0x80146108u + 31 * 1u));
                        pp_st_s8(0x8015F734u, pp_ld_s8(0x80146108u + 6 * 1u));
                        pp_st_s8(0x801613A9u, pp_ld_s8(0x80146108u + 11 * 1u));
                        break;
                        case 1:
                            pp_st_s16(0x80152734u, 1);
                        pp_st_s16(0x80142724u, 0);
                        pp_st_s8(0x80152570u, pp_ld_s8(0x80146108u + 27 * 1u));
                        configuration_mode = pp_ld_s8(0x80146108u + 28 * 1u);
                        pp_st_s8(0x80140A04u, (s8)(configuration_mode > 0));
                        pp_st_s8(0x8013F1D9u, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, pp_ld_s8(0x80146108u + 23 * 1u));
                        pp_st_s8(0x80152030u, pp_ld_s8(0x80146108u + 24 * 1u));
                        pp_st_s8(0x80150EFCu, pp_ld_s8(0x80146108u + 26 * 1u));
                        pp_st_s8(0x80142760u, 0);
                        pp_st_s8(0x8015F734u, pp_ld_s8(0x80146108u + 6 * 1u));
                        pp_st_s8(0x801613A9u, pp_ld_s8(0x80146108u + 11 * 1u));
                        break;
                        case 2:
                            pp_st_s16(0x80152734u, 3);
                        pp_st_s16(0x80142724u, 0);
                        pp_st_s8(0x80152570u, pp_ld_s8(0x80146108u + 27 * 1u));
                        pp_st_s8(0x80140A04u, 0);
                        pp_st_s8(0x8013F1D9u, 0);
                        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
                        pp_st_s8(0x80142726u, 0);
                        pp_st_s8(0x801543C8u, 1);
                        pp_st_s8(0x80152030u, 2);
                        pp_st_s8(0x801426ECu, pp_ld_s8(0x80146108u + 25 * 1u));
                        pp_st_s8(0x80150EFCu, 0);
                        pp_st_s8(0x80142760u, 0);
                        pp_st_s8(0x8015F734u, pp_ld_s8(0x80146108u + 6 * 1u));
                        pp_st_s8(0x801613A9u, pp_ld_s8(0x80146108u + 11 * 1u));
                        break;
                        case 3:
                            pp_st_s16(0x80152734u, 3);
                        pp_st_s16(0x80142724u, 5);
                        options = 0x801543D8u + (u32)pp_ld_s8(0x80154628u) * 5u;
                        pp_st_s8(0x80152570u, (s8)pp_ld_u8(options + 1 * 1u));
                        pp_st_s8(0x80140A04u, (s8)pp_ld_u8(options + 2 * 1u));
                        pp_st_s8(0x8013F1D9u, 0);
                        pp_st_s8(0x8013F1D8u, (s8)pp_ld_u8(options + 3 * 1u));
                        pp_st_s8(0x80142726u, (s8)pp_ld_u8(options + 4 * 1u));
                        pp_st_s8(0x801543C8u, 1);
                        player = pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*InputRecord.player*/);
                        pp_st_s8(0x80152030u, (s8)pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 0 /*Player.state*/) + 44 /*PlayerState.profile*/) + 0 /*Profile.stats*/) + 1787 /*Stats.option_b*/));
                        pp_st_s8(0x80150EFCu, 2);
                        pp_st_s8(0x80142760u, (s8)pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(player + 0 /*Player.state*/) + 44 /*PlayerState.profile*/) + 0 /*Profile.stats*/) + 1785 /*Stats.option_a*/));
                        pp_st_s8(0x8015F734u, pp_ld_s8(0x80146108u + 6 * 1u));
                        pp_st_s8(0x801613A9u, pp_ld_s8(0x80146108u + 11 * 1u));
                        break;
                        case 4:
                            pp_st_s16(0x80152734u, 1);
                        pp_st_s16(0x80142724u, 0);
                        pp_st_s8(0x80152570u, 0);
                        configuration_mode = pp_ld_s8(0x80146108u + 28 * 1u);
                        pp_st_s8(0x80140A04u, (s8)(configuration_mode > 0));
                        pp_st_s8(0x8013F1D9u, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, 0);
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, pp_ld_s8(0x80146108u + 23 * 1u));
                        pp_st_s8(0x80152030u, 0);
                        pp_st_s8(0x80150EFCu, 0);
                        pp_st_s8(0x80142760u, 0);
                        pp_st_s32(0x801407BCu, pp_ld_s8(0x80146108u + 32 * 1u));
                        pp_st_s32(0x801407DCu, pp_ld_s8(0x80146108u + 33 * 1u));
                        pp_st_s32(0x80140A00u, pp_ld_s8(0x80146108u + 34 * 1u));
                        pp_st_s32(0x80140804u, pp_ld_s8(0x80146108u + 35 * 1u));
                        pp_st_s32(0x80140AD8u, pp_ld_s8(0x80146108u + 36 * 1u));
                        pp_st_s8(0x80156BDCu, 0);
                        pp_st_s8(0x8015F734u, 0);
                        pp_st_s8(0x801613A9u, pp_ld_s8(0x80146108u + 11 * 1u));
                        break;
                        case 5:
                            pp_st_s16(0x80152734u, 1);
                        pp_st_s16(0x80142724u, 0);
                        pp_st_s8(0x80152570u, 0);
                        configuration_mode = pp_ld_s8(0x80146108u + 28 * 1u);
                        pp_st_s8(0x80140A04u, (s8)(configuration_mode > 0));
                        pp_st_s8(0x8013F1D9u, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, 0);
                        pp_st_s8(0x80142726u, 0);
                        pp_st_s8(0x801543C8u, pp_ld_s8(0x80146108u + 23 * 1u));
                        pp_st_s8(0x80152030u, 0);
                        pp_st_s8(0x80150EFCu, 0);
                        pp_st_s8(0x80142760u, 0);
                        pp_st_s8(0x80156BDCu, 0);
                        pp_st_s8(0x8015F734u, 0);
                        pp_st_s8(0x801613A9u, 0);
                        break;
                        case 6:
                            pp_st_s16(0x80152734u, 1);
                        pp_st_s16(0x80142724u, 0);
                        pp_st_s8(0x80152570u, 0);
                        configuration_mode = pp_ld_s8(0x80146108u + 28 * 1u);
                        pp_st_s8(0x80140A04u, (s8)(configuration_mode > 0));
                        pp_st_s8(0x8013F1D9u, (s8)(configuration_mode >= 2));
                        pp_st_s8(0x8013F1D8u, 0);
                        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
                        pp_st_s8(0x801543C8u, pp_ld_s8(0x80146108u + 23 * 1u));
                        pp_st_s8(0x80152030u, 0);
                        pp_st_s8(0x80150EFCu, 0);
                        pp_st_s8(0x80142760u, 0);
                        pp_st_s8(0x8015F72Cu, 0);
                        pp_st_s32(0x80140B08u, pp_ld_s8(0x80146108u + 37 * 1u));
                        pp_st_s32(0x80142510u, pp_ld_s8(0x80146108u + 38 * 1u));
                        pp_st_s32(0x80140BD8u, pp_ld_s8(0x80146108u + 39 * 1u));
                        pp_st_s8(0x80156BDCu, 0);
                        pp_st_s8(0x8015F734u, 0);
                        pp_st_s8(0x801613A9u, 0);
                        break;
                    }
            }
        if (pp_ld_u32(0x801174B4u) & 2080636926)
            {
                pp_st_s8(0x80140A04u, 0);
                pp_st_s8(0x8013F1D9u, 0);
            }
    }
}

PPRet pp_thunk_init_state_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_state_begin();
    return r;
}
const PPPortInfo pp_info_init_state_begin = { "init_state_begin", 0x800C9BE0u, "", 'v', 32, pp_thunk_init_state_begin, 'g' };
