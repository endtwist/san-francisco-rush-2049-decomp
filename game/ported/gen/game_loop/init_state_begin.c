/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : init_state_begin
 *   ROM addr : 0x800C9BE0   size: 1816 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_large_init_state/group.c (byte-matched; lock src/blob/groups/codex_large_init_state/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/init_state_begin.c (see docs/058). */
#include "pp_rt.h"

void pp_init_state_begin(void);

/* init_state_begin @ 0x800C9BE0: mechanically ported by port.py */
void pp_init_state_begin(void)
{
    {
        s32 i;
        s32 setting;
        s8 configuration_mode;
        u32 options;
        u32 player;
        if ((!((pp_ld_u32(0x801174B4u) & ((u32)(8))))))
            {
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        if ((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*InputRecord.player*/)) != ((u32)(0))))
                            {
                                for ((setting = (s32)(0)); (setting < 21); (setting++))
                                    {
                                        pp_call_v(0x800B4818u, "iii", "audio_bus_mix", 3, pp_ai((u32)(pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*InputRecord.player*/)))), pp_ai((u32)(((u8)(setting)))), pp_ai((u32)(pp_ld_s8((0x80146108u + (u32)(setting) * 1u)))));
                                    }
                            }
                    }
            }
        pp_st_s8(0x80156BDCu, pp_ld_s8((0x80146108u + (u32)(0) * 1u)));
        pp_st_s8(0x80156CE8u, pp_ld_s8((0x80146108u + (u32)(1) * 1u)));
        pp_st_s8(0x8015723Cu, pp_ld_s8((0x80146108u + (u32)(2) * 1u)));
        pp_st_s8(0x8015B24Cu, pp_ld_s8((0x80146108u + (u32)(3) * 1u)));
        pp_st_s8(0x8015B25Cu, pp_ld_s8((0x80146108u + (u32)(4) * 1u)));
        pp_st_s8(0x8015F72Cu, pp_ld_s8((0x80146108u + (u32)(5) * 1u)));
        pp_st_s8(0x8016137Cu, pp_ld_s8((0x80146108u + (u32)(7) * 1u)));
        pp_st_s8(0x80161394u, pp_ld_s8((0x80146108u + (u32)(8) * 1u)));
        pp_st_s8(0x801613AAu, pp_ld_s8((0x80146108u + (u32)(9) * 1u)));
        pp_st_s8(0x801613A8u, pp_ld_s8((0x80146108u + (u32)(10) * 1u)));
        pp_st_s8(0x801613A0u, pp_ld_s8((0x80146108u + (u32)(18) * 1u)));
        if ((pp_ld_u32(0x801174B4u) & ((u32)(8))))
            {
                pp_st_s16(0x80152734u, ((s16)(3)));
                pp_st_s16(0x80142724u, ((s16)(6)));
                pp_st_s8(0x80152570u, ((s8)(0)));
                pp_st_s8(0x80140A04u, ((s8)(0)));
                pp_st_s8(0x8013F1D9u, ((s8)(0)));
                pp_st_s8(0x8013F1D8u, ((s8)(0)));
                pp_st_s8(0x80142726u, ((s8)(0)));
                pp_st_s8(0x801543C8u, ((s8)(1)));
                pp_st_s8(0x80152030u, ((s8)(2)));
                pp_st_s8(0x80150EFCu, ((s8)(2)));
                pp_st_s8(0x80142760u, ((s8)(0)));
            }
        else
            {
                switch (pp_ld_s32(0x8014A110u))
                    {
                        case 0:
                            pp_st_s16(0x80152734u, ((s16)(pp_ld_s8((0x80146108u + (u32)(21) * 1u)))));
                        pp_st_s16(0x80142724u, ((s16)(pp_ld_s8((0x80146108u + (u32)(22) * 1u)))));
                        if ((((s32)(pp_ld_s16(0x8014A108u))) >= 3))
                            pp_st_s16(0x80142724u, ((s16)(0)));
                        pp_st_s8(0x80152570u, pp_ld_s8((0x80146108u + (u32)(27) * 1u)));
                        (configuration_mode = (s8)(pp_ld_s8((0x80146108u + (u32)(28) * 1u))));
                        pp_st_s8(0x80140A04u, ((s8)((((s32)(configuration_mode)) > 0))));
                        pp_st_s8(0x8013F1D9u, ((s8)((((s32)(configuration_mode)) >= 2))));
                        pp_st_s8(0x8013F1D8u, pp_ld_s8((0x80146108u + (u32)(29) * 1u)));
                        pp_st_s8(0x80142726u, pp_ld_s8((0x80146108u + (u32)(30) * 1u)));
                        pp_st_s8(0x801543C8u, pp_ld_s8((0x80146108u + (u32)(23) * 1u)));
                        pp_st_s8(0x80152030u, pp_ld_s8((0x80146108u + (u32)(24) * 1u)));
                        pp_st_s8(0x80150EFCu, pp_ld_s8((0x80146108u + (u32)(26) * 1u)));
                        pp_st_s8(0x80142760u, pp_ld_s8((0x80146108u + (u32)(31) * 1u)));
                        pp_st_s8(0x8015F734u, pp_ld_s8((0x80146108u + (u32)(6) * 1u)));
                        pp_st_s8(0x801613A9u, pp_ld_s8((0x80146108u + (u32)(11) * 1u)));
                        break;
                        case 1:
                            pp_st_s16(0x80152734u, ((s16)(1)));
                        pp_st_s16(0x80142724u, ((s16)(0)));
                        pp_st_s8(0x80152570u, pp_ld_s8((0x80146108u + (u32)(27) * 1u)));
                        (configuration_mode = (s8)(pp_ld_s8((0x80146108u + (u32)(28) * 1u))));
                        pp_st_s8(0x80140A04u, ((s8)((((s32)(configuration_mode)) > 0))));
                        pp_st_s8(0x8013F1D9u, ((s8)((((s32)(configuration_mode)) >= 2))));
                        pp_st_s8(0x8013F1D8u, pp_ld_s8((0x80146108u + (u32)(29) * 1u)));
                        pp_st_s8(0x80142726u, pp_ld_s8((0x80146108u + (u32)(30) * 1u)));
                        pp_st_s8(0x801543C8u, pp_ld_s8((0x80146108u + (u32)(23) * 1u)));
                        pp_st_s8(0x80152030u, pp_ld_s8((0x80146108u + (u32)(24) * 1u)));
                        pp_st_s8(0x80150EFCu, pp_ld_s8((0x80146108u + (u32)(26) * 1u)));
                        pp_st_s8(0x80142760u, ((s8)(0)));
                        pp_st_s8(0x8015F734u, pp_ld_s8((0x80146108u + (u32)(6) * 1u)));
                        pp_st_s8(0x801613A9u, pp_ld_s8((0x80146108u + (u32)(11) * 1u)));
                        break;
                        case 2:
                            pp_st_s16(0x80152734u, ((s16)(3)));
                        pp_st_s16(0x80142724u, ((s16)(0)));
                        pp_st_s8(0x80152570u, pp_ld_s8((0x80146108u + (u32)(27) * 1u)));
                        pp_st_s8(0x80140A04u, ((s8)(0)));
                        pp_st_s8(0x8013F1D9u, ((s8)(0)));
                        pp_st_s8(0x8013F1D8u, pp_ld_s8((0x80146108u + (u32)(29) * 1u)));
                        pp_st_s8(0x80142726u, ((s8)(0)));
                        pp_st_s8(0x801543C8u, ((s8)(1)));
                        pp_st_s8(0x80152030u, ((s8)(2)));
                        pp_st_s8(0x801426ECu, pp_ld_s8((0x80146108u + (u32)(25) * 1u)));
                        pp_st_s8(0x80150EFCu, ((s8)(0)));
                        pp_st_s8(0x80142760u, ((s8)(0)));
                        pp_st_s8(0x8015F734u, pp_ld_s8((0x80146108u + (u32)(6) * 1u)));
                        pp_st_s8(0x801613A9u, pp_ld_s8((0x80146108u + (u32)(11) * 1u)));
                        break;
                        case 3:
                            pp_st_s16(0x80152734u, ((s16)(3)));
                        pp_st_s16(0x80142724u, ((s16)(5)));
                        (options = (u32)((0x801543D8u + (u32)(pp_ld_s8(0x80154628u)) * 5u)));
                        pp_st_s8(0x80152570u, ((s8)(pp_ld_u8((options + (u32)(1) * 1u)))));
                        pp_st_s8(0x80140A04u, ((s8)(pp_ld_u8((options + (u32)(2) * 1u)))));
                        pp_st_s8(0x8013F1D9u, ((s8)(0)));
                        pp_st_s8(0x8013F1D8u, ((s8)(pp_ld_u8((options + (u32)(3) * 1u)))));
                        pp_st_s8(0x80142726u, ((s8)(pp_ld_u8((options + (u32)(4) * 1u)))));
                        pp_st_s8(0x801543C8u, ((s8)(1)));
                        (player = (u32)(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*InputRecord.player*/))));
                        pp_st_s8(0x80152030u, ((s8)(pp_ld_u8((pp_ld_u32((pp_ld_u32((pp_ld_u32((player + 0 /*Player.state*/)) + 44 /*PlayerState.profile*/)) + 0 /*Profile.stats*/)) + 1787 /*Stats.option_b*/)))));
                        pp_st_s8(0x80150EFCu, ((s8)(2)));
                        pp_st_s8(0x80142760u, ((s8)(pp_ld_u8((pp_ld_u32((pp_ld_u32((pp_ld_u32((player + 0 /*Player.state*/)) + 44 /*PlayerState.profile*/)) + 0 /*Profile.stats*/)) + 1785 /*Stats.option_a*/)))));
                        pp_st_s8(0x8015F734u, pp_ld_s8((0x80146108u + (u32)(6) * 1u)));
                        pp_st_s8(0x801613A9u, pp_ld_s8((0x80146108u + (u32)(11) * 1u)));
                        break;
                        case 4:
                            pp_st_s16(0x80152734u, ((s16)(1)));
                        pp_st_s16(0x80142724u, ((s16)(0)));
                        pp_st_s8(0x80152570u, ((s8)(0)));
                        (configuration_mode = (s8)(pp_ld_s8((0x80146108u + (u32)(28) * 1u))));
                        pp_st_s8(0x80140A04u, ((s8)((((s32)(configuration_mode)) > 0))));
                        pp_st_s8(0x8013F1D9u, ((s8)((((s32)(configuration_mode)) >= 2))));
                        pp_st_s8(0x8013F1D8u, ((s8)(0)));
                        pp_st_s8(0x80142726u, pp_ld_s8((0x80146108u + (u32)(30) * 1u)));
                        pp_st_s8(0x801543C8u, pp_ld_s8((0x80146108u + (u32)(23) * 1u)));
                        pp_st_s8(0x80152030u, ((s8)(0)));
                        pp_st_s8(0x80150EFCu, ((s8)(0)));
                        pp_st_s8(0x80142760u, ((s8)(0)));
                        pp_st_s32(0x801407BCu, ((s32)(pp_ld_s8((0x80146108u + (u32)(32) * 1u)))));
                        pp_st_s32(0x801407DCu, ((s32)(pp_ld_s8((0x80146108u + (u32)(33) * 1u)))));
                        pp_st_s32(0x80140A00u, ((s32)(pp_ld_s8((0x80146108u + (u32)(34) * 1u)))));
                        pp_st_s32(0x80140804u, ((s32)(pp_ld_s8((0x80146108u + (u32)(35) * 1u)))));
                        pp_st_s32(0x80140AD8u, ((s32)(pp_ld_s8((0x80146108u + (u32)(36) * 1u)))));
                        pp_st_s8(0x80156BDCu, ((s8)(0)));
                        pp_st_s8(0x8015F734u, ((s8)(0)));
                        pp_st_s8(0x801613A9u, pp_ld_s8((0x80146108u + (u32)(11) * 1u)));
                        break;
                        case 5:
                            pp_st_s16(0x80152734u, ((s16)(1)));
                        pp_st_s16(0x80142724u, ((s16)(0)));
                        pp_st_s8(0x80152570u, ((s8)(0)));
                        (configuration_mode = (s8)(pp_ld_s8((0x80146108u + (u32)(28) * 1u))));
                        pp_st_s8(0x80140A04u, ((s8)((((s32)(configuration_mode)) > 0))));
                        pp_st_s8(0x8013F1D9u, ((s8)((((s32)(configuration_mode)) >= 2))));
                        pp_st_s8(0x8013F1D8u, ((s8)(0)));
                        pp_st_s8(0x80142726u, ((s8)(0)));
                        pp_st_s8(0x801543C8u, pp_ld_s8((0x80146108u + (u32)(23) * 1u)));
                        pp_st_s8(0x80152030u, ((s8)(0)));
                        pp_st_s8(0x80150EFCu, ((s8)(0)));
                        pp_st_s8(0x80142760u, ((s8)(0)));
                        pp_st_s8(0x80156BDCu, ((s8)(0)));
                        pp_st_s8(0x8015F734u, ((s8)(0)));
                        pp_st_s8(0x801613A9u, ((s8)(0)));
                        break;
                        case 6:
                            pp_st_s16(0x80152734u, ((s16)(1)));
                        pp_st_s16(0x80142724u, ((s16)(0)));
                        pp_st_s8(0x80152570u, ((s8)(0)));
                        (configuration_mode = (s8)(pp_ld_s8((0x80146108u + (u32)(28) * 1u))));
                        pp_st_s8(0x80140A04u, ((s8)((((s32)(configuration_mode)) > 0))));
                        pp_st_s8(0x8013F1D9u, ((s8)((((s32)(configuration_mode)) >= 2))));
                        pp_st_s8(0x8013F1D8u, ((s8)(0)));
                        pp_st_s8(0x80142726u, pp_ld_s8((0x80146108u + (u32)(30) * 1u)));
                        pp_st_s8(0x801543C8u, pp_ld_s8((0x80146108u + (u32)(23) * 1u)));
                        pp_st_s8(0x80152030u, ((s8)(0)));
                        pp_st_s8(0x80150EFCu, ((s8)(0)));
                        pp_st_s8(0x80142760u, ((s8)(0)));
                        pp_st_s8(0x8015F72Cu, ((s8)(0)));
                        pp_st_s32(0x80140B08u, ((s32)(pp_ld_s8((0x80146108u + (u32)(37) * 1u)))));
                        pp_st_s32(0x80142510u, ((s32)(pp_ld_s8((0x80146108u + (u32)(38) * 1u)))));
                        pp_st_s32(0x80140BD8u, ((s32)(pp_ld_s8((0x80146108u + (u32)(39) * 1u)))));
                        pp_st_s8(0x80156BDCu, ((s8)(0)));
                        pp_st_s8(0x8015F734u, ((s8)(0)));
                        pp_st_s8(0x801613A9u, ((s8)(0)));
                        break;
                    }
            }
        if ((pp_ld_u32(0x801174B4u) & ((u32)(2080636926))))
            {
                pp_st_s8(0x80140A04u, ((s8)(0)));
                pp_st_s8(0x8013F1D9u, ((s8)(0)));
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
