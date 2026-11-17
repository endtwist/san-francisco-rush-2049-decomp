/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : options_defaults_init
 *   ROM addr : 0x800DE45C   size: 1020 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_config_apply_b121/group.c:options_defaults_init (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/frontend/options_defaults_init.c. */
#include "pp_rt.h"

void pp_options_defaults_init(void);

/* options_defaults_init @ 0x800DE45C: mechanically ported by port.py */
void pp_options_defaults_init(void)
{
    {
        s32 i;
        u32 state;
        pp_st_s8(0x8014A118u + 0 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s8(0x8014A118u + 0 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s32(0x8014A118u + 0 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 0 * 76u + 0 /*Config76.index*/, 0);
        pp_st_s8(0x8014A118u + 1 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s8(0x8014A118u + 1 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s32(0x8014A118u + 1 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 1 * 76u + 0 /*Config76.index*/, 1);
        pp_st_s8(0x8014A118u + 2 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s32(0x8014A118u + 2 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 2 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s8(0x8014A118u + 2 * 76u + 0 /*Config76.index*/, 2);
        pp_st_s8(0x8014A118u + 3 * 76u + 1 /*Config76.state*/, 5);
        pp_st_s8(0x8014A118u + 3 * 76u + 66 /*Config76.active*/, 0);
        pp_st_s32(0x8014A118u + 3 * 76u + 68 /*Config76.handle*/, -1);
        pp_st_s8(0x8014A118u + 3 * 76u + 0 /*Config76.index*/, 3);
        pp_call_v(0x800D7E88u, "i", "controls_map_apply", 1, pp_ai(1));
        for (i = 0; i < 41; i++)
            pp_st_s8(0x80146108u + (u32)i * 1u, (s8)(s32)pp_call_i(0x800CCB40u, "i", "option_default_get", 1, pp_ai((u32)i)));
        pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((f32)pp_ld_s8(0x80146108u + 13 * 1u) / 1.0e1f), pp_af(pp_ld_f32(0x80124308u)), pp_ai(0), pp_ai(1));
        pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((f32)pp_ld_s8(0x80146108u + 12 * 1u) / 1.0e1f), pp_af(pp_ld_f32(0x8012430Cu)), pp_ai(1), pp_ai(0));
        pp_call_v(0x800D6E00u, "i", "snd_cmd_music_fade_post", 1, pp_ai((u32)(s32)pp_ld_s8(0x80146108u + 15 * 1u)));
        pp_st_s16(0x80152734u, pp_ld_s8(0x80146108u + 21 * 1u));
        state = 0x801164A4u;
        pp_st_s16(0x80142724u, pp_ld_s8(0x80146108u + 22 * 1u));
        pp_st_s8(0x80156BDCu, pp_ld_s8(0x80146108u + 0 * 1u));
        pp_st_s8(0x801543C8u, pp_ld_s8(0x80146108u + 23 * 1u));
        pp_st_s8(0x80156CE8u, pp_ld_s8(0x80146108u + 1 * 1u));
        pp_st_s8(0x8015723Cu, pp_ld_s8(0x80146108u + 2 * 1u));
        pp_st_s8(0x8015B24Cu, pp_ld_s8(0x80146108u + 3 * 1u));
        pp_st_s8(0x8015B25Cu, pp_ld_s8(0x80146108u + 4 * 1u));
        pp_st_s8(0x8015F72Cu, pp_ld_s8(0x80146108u + 5 * 1u));
        pp_st_s8(0x8015F734u, pp_ld_s8(0x80146108u + 6 * 1u));
        pp_st_s8(0x8016137Cu, pp_ld_s8(0x80146108u + 7 * 1u));
        pp_st_s8(0x80161394u, pp_ld_s8(0x80146108u + 8 * 1u));
        pp_st_s8(0x80152030u, pp_ld_s8(0x80146108u + 24 * 1u));
        pp_st_s8(0x801426ECu, pp_ld_s8(0x80146108u + 25 * 1u));
        pp_st_s8(0x80150EFCu, pp_ld_s8(0x80146108u + 26 * 1u));
        pp_st_s8(0x80152570u, pp_ld_s8(0x80146108u + 27 * 1u));
        pp_st_s8(0x80140A04u, (s8)(pp_ld_s8(0x80146108u + 28 * 1u) > 0));
        pp_st_s8(0x8013F1D9u, (s8)(pp_ld_s8(0x80146108u + 28 * 1u) >= 2));
        pp_st_s8(0x8013F1D8u, pp_ld_s8(0x80146108u + 29 * 1u));
        pp_st_s8(0x80142726u, pp_ld_s8(0x80146108u + 30 * 1u));
        pp_st_s8(0x801613AAu, pp_ld_s8(0x80146108u + 9 * 1u));
        pp_st_s8(0x80142760u, pp_ld_s8(0x80146108u + 31 * 1u));
        pp_st_s8(0x801613A8u, pp_ld_s8(0x80146108u + 10 * 1u));
        pp_st_s8(0x801613A9u, pp_ld_s8(0x80146108u + 11 * 1u));
        pp_st_s16(0x8013FEC8u, pp_ld_s8(0x80146108u + 16 * 1u));
        pp_st_s8(0x801613A0u, pp_ld_s8(0x80146108u + 18 * 1u));
        pp_st_s32(0x801407BCu, pp_ld_s8(0x80146108u + 32 * 1u));
        pp_st_s32(0x801407DCu, pp_ld_s8(0x80146108u + 33 * 1u));
        pp_st_s32(0x80140804u, pp_ld_s8(0x80146108u + 35 * 1u));
        pp_st_s32(0x80140A00u, pp_ld_s8(0x80146108u + 34 * 1u));
        pp_st_s32(0x80140AD8u, pp_ld_s8(0x80146108u + 36 * 1u));
        pp_st_s32(0x80140B08u, pp_ld_s8(0x80146108u + 37 * 1u));
        pp_st_s32(0x80140BD8u, pp_ld_s8(0x80146108u + 39 * 1u));
        pp_st_s32(0x80142510u, pp_ld_s8(0x80146108u + 38 * 1u));
        pp_st_s8(0x8017A4D8u, 0);
        pp_st_s8(0x801427A0u, 0);
        pp_st_s8(0x8013FECCu, 0);
        pp_st_s8(0x8013FECDu, 0);
        pp_st_s16(state + 3 * 2u, 0);
        pp_st_s8(0x80151AD8u, 0);
        pp_st_s8(0x801403D0u, 0);
        pp_st_s8(0x80142B00u, 0);
        pp_st_s8(0x80140418u, 0);
        pp_st_s8(0x8014061Au, 0);
        pp_st_s8(0x8013F2FCu, 0);
        pp_st_s8(0x80142DB0u, 0);
        pp_st_s8(0x80143F1Cu, 0);
        pp_st_s8(0x8017A634u, 0);
        pp_st_s16(state + 13 * 2u, pp_st_s16(state + 14 * 2u, pp_st_s16(state + 15 * 2u, pp_st_s16(state + 16 * 2u, 0))));
        pp_st_s8(0x801427A1u, 0);
        pp_st_s8(0x801407B0u, 0);
        pp_st_s8(0x801613ABu, 0);
        pp_st_s8(0x801407D0u, 0);
        pp_st_s8(0x80146180u + 1 * 1u, 0);
        pp_st_s8(0x80146180u + 2 * 1u, 0);
        pp_st_s8(0x80146180u + 3 * 1u, 0);
        pp_st_s8(0x80146180u + 0 * 1u, 0);
        pp_st_s16(0x80151AD0u, 1);
        pp_st_s16(0x8014A108u, 1);
    }
}

PPRet pp_thunk_options_defaults_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_defaults_init();
    return r;
}
const PPPortInfo pp_info_options_defaults_init = { "options_defaults_init", 0x800DE45Cu, "", 'v', 32, pp_thunk_options_defaults_init, 'g' };
