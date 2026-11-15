/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800DE45C
 *   ROM addr : 0x800DE45C   size: 1020 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_config_apply_b121/group.c:func_800DE45C (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800DE45C.c. */
#include "pp_rt.h"

void pp_func_800DE45C(void);

/* func_800DE45C @ 0x800DE45C: mechanically ported by port.py */
void pp_func_800DE45C(void)
{
    {
        s32 i;
        u32 state;
        pp_st_s8(((0x8014A118u + (u32)(0) * 76u) + 1 /*Config76.state*/), ((s8)(5)));
        pp_st_s8(((0x8014A118u + (u32)(0) * 76u) + 66 /*Config76.active*/), ((s8)(0)));
        pp_st_s32(((0x8014A118u + (u32)(0) * 76u) + 68 /*Config76.handle*/), (-1));
        pp_st_s8(((0x8014A118u + (u32)(0) * 76u) + 0 /*Config76.index*/), ((s8)(0)));
        pp_st_s8(((0x8014A118u + (u32)(1) * 76u) + 1 /*Config76.state*/), ((s8)(5)));
        pp_st_s8(((0x8014A118u + (u32)(1) * 76u) + 66 /*Config76.active*/), ((s8)(0)));
        pp_st_s32(((0x8014A118u + (u32)(1) * 76u) + 68 /*Config76.handle*/), (-1));
        pp_st_s8(((0x8014A118u + (u32)(1) * 76u) + 0 /*Config76.index*/), ((s8)(1)));
        pp_st_s8(((0x8014A118u + (u32)(2) * 76u) + 1 /*Config76.state*/), ((s8)(5)));
        pp_st_s32(((0x8014A118u + (u32)(2) * 76u) + 68 /*Config76.handle*/), (-1));
        pp_st_s8(((0x8014A118u + (u32)(2) * 76u) + 66 /*Config76.active*/), ((s8)(0)));
        pp_st_s8(((0x8014A118u + (u32)(2) * 76u) + 0 /*Config76.index*/), ((s8)(2)));
        pp_st_s8(((0x8014A118u + (u32)(3) * 76u) + 1 /*Config76.state*/), ((s8)(5)));
        pp_st_s8(((0x8014A118u + (u32)(3) * 76u) + 66 /*Config76.active*/), ((s8)(0)));
        pp_st_s32(((0x8014A118u + (u32)(3) * 76u) + 68 /*Config76.handle*/), (-1));
        pp_st_s8(((0x8014A118u + (u32)(3) * 76u) + 0 /*Config76.index*/), ((s8)(3)));
        pp_call_v(0x800D7E88u, "i", "drone_target_update", 1, pp_ai((u32)(1)));
        for ((i = (s32)(0)); (i < 41); (i++))
            pp_st_s8((0x80146108u + (u32)(i) * 1u), ((s8)(((s32)pp_call_i(0x800CCB40u, "i", "func_800CCB40", 1, pp_ai((u32)(i)))))));
        pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(pp_ld_s8((0x80146108u + (u32)(13) * 1u)))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x80124308u)), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(1)))));
        pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(pp_ld_s8((0x80146108u + (u32)(12) * 1u)))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x8012430Cu)), pp_ai((u32)(((s8)(1)))), pp_ai((u32)(((s8)(0)))));
        pp_call_v(0x800D6E00u, "i", "func_800D6E00", 1, pp_ai((u32)(((s32)(pp_ld_s8((0x80146108u + (u32)(15) * 1u)))))));
        pp_st_s16(0x80152734u, ((s16)(pp_ld_s8((0x80146108u + (u32)(21) * 1u)))));
        (state = (u32)(0x801164A4u));
        pp_st_s16(0x80142724u, ((s16)(pp_ld_s8((0x80146108u + (u32)(22) * 1u)))));
        pp_st_s8(0x80156BDCu, pp_ld_s8((0x80146108u + (u32)(0) * 1u)));
        pp_st_s8(0x801543C8u, pp_ld_s8((0x80146108u + (u32)(23) * 1u)));
        pp_st_s8(0x80156CE8u, pp_ld_s8((0x80146108u + (u32)(1) * 1u)));
        pp_st_s8(0x8015723Cu, pp_ld_s8((0x80146108u + (u32)(2) * 1u)));
        pp_st_s8(0x8015B24Cu, pp_ld_s8((0x80146108u + (u32)(3) * 1u)));
        pp_st_s8(0x8015B25Cu, pp_ld_s8((0x80146108u + (u32)(4) * 1u)));
        pp_st_s8(0x8015F72Cu, pp_ld_s8((0x80146108u + (u32)(5) * 1u)));
        pp_st_s8(0x8015F734u, pp_ld_s8((0x80146108u + (u32)(6) * 1u)));
        pp_st_s8(0x8016137Cu, pp_ld_s8((0x80146108u + (u32)(7) * 1u)));
        pp_st_s8(0x80161394u, pp_ld_s8((0x80146108u + (u32)(8) * 1u)));
        pp_st_s8(0x80152030u, pp_ld_s8((0x80146108u + (u32)(24) * 1u)));
        pp_st_s8(0x801426ECu, pp_ld_s8((0x80146108u + (u32)(25) * 1u)));
        pp_st_s8(0x80150EFCu, pp_ld_s8((0x80146108u + (u32)(26) * 1u)));
        pp_st_s8(0x80152570u, pp_ld_s8((0x80146108u + (u32)(27) * 1u)));
        pp_st_s8(0x80140A04u, ((s8)((((s32)(pp_ld_s8((0x80146108u + (u32)(28) * 1u)))) > 0))));
        pp_st_s8(0x8013F1D9u, ((s8)((((s32)(pp_ld_s8((0x80146108u + (u32)(28) * 1u)))) >= 2))));
        pp_st_s8(0x8013F1D8u, pp_ld_s8((0x80146108u + (u32)(29) * 1u)));
        pp_st_s8(0x80142726u, pp_ld_s8((0x80146108u + (u32)(30) * 1u)));
        pp_st_s8(0x801613AAu, pp_ld_s8((0x80146108u + (u32)(9) * 1u)));
        pp_st_s8(0x80142760u, pp_ld_s8((0x80146108u + (u32)(31) * 1u)));
        pp_st_s8(0x801613A8u, pp_ld_s8((0x80146108u + (u32)(10) * 1u)));
        pp_st_s8(0x801613A9u, pp_ld_s8((0x80146108u + (u32)(11) * 1u)));
        pp_st_s16(0x8013FEC8u, ((s16)(pp_ld_s8((0x80146108u + (u32)(16) * 1u)))));
        pp_st_s8(0x801613A0u, pp_ld_s8((0x80146108u + (u32)(18) * 1u)));
        pp_st_s32(0x801407BCu, ((s32)(pp_ld_s8((0x80146108u + (u32)(32) * 1u)))));
        pp_st_s32(0x801407DCu, ((s32)(pp_ld_s8((0x80146108u + (u32)(33) * 1u)))));
        pp_st_s32(0x80140804u, ((s32)(pp_ld_s8((0x80146108u + (u32)(35) * 1u)))));
        pp_st_s32(0x80140A00u, ((s32)(pp_ld_s8((0x80146108u + (u32)(34) * 1u)))));
        pp_st_s32(0x80140AD8u, ((s32)(pp_ld_s8((0x80146108u + (u32)(36) * 1u)))));
        pp_st_s32(0x80140B08u, ((s32)(pp_ld_s8((0x80146108u + (u32)(37) * 1u)))));
        pp_st_s32(0x80140BD8u, ((s32)(pp_ld_s8((0x80146108u + (u32)(39) * 1u)))));
        pp_st_s32(0x80142510u, ((s32)(pp_ld_s8((0x80146108u + (u32)(38) * 1u)))));
        pp_st_s8(0x8017A4D8u, ((s8)(0)));
        pp_st_s8(0x801427A0u, ((s8)(0)));
        pp_st_s8(0x8013FECCu, ((s8)(0)));
        pp_st_s8(0x8013FECDu, ((s8)(0)));
        pp_st_s16((state + (u32)(3) * 2u), ((s16)(0)));
        pp_st_s8(0x80151AD8u, ((s8)(0)));
        pp_st_s8(0x801403D0u, ((s8)(0)));
        pp_st_s8(0x80142B00u, ((s8)(0)));
        pp_st_s8(0x80140418u, ((s8)(0)));
        pp_st_s8(0x8014061Au, ((s8)(0)));
        pp_st_s8(0x8013F2FCu, ((s8)(0)));
        pp_st_s8(0x80142DB0u, ((s8)(0)));
        pp_st_s8(0x80143F1Cu, ((s8)(0)));
        pp_st_s8(0x8017A634u, ((s8)(0)));
        pp_st_s16((state + (u32)(13) * 2u), pp_st_s16((state + (u32)(14) * 2u), pp_st_s16((state + (u32)(15) * 2u), pp_st_s16((state + (u32)(16) * 2u), ((s16)(0))))));
        pp_st_s8(0x801427A1u, ((s8)(0)));
        pp_st_s8(0x801407B0u, ((s8)(0)));
        pp_st_s8(0x801613ABu, ((s8)(0)));
        pp_st_s8(0x801407D0u, ((s8)(0)));
        pp_st_s8((0x80146180u + (u32)(1) * 1u), ((s8)(0)));
        pp_st_s8((0x80146180u + (u32)(2) * 1u), ((s8)(0)));
        pp_st_s8((0x80146180u + (u32)(3) * 1u), ((s8)(0)));
        pp_st_s8((0x80146180u + (u32)(0) * 1u), ((s8)(0)));
        pp_st_s16(0x80151AD0u, ((s16)(1)));
        pp_st_s16(0x8014A108u, ((s16)(1)));
    }
}

PPRet pp_thunk_func_800DE45C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DE45C();
    return r;
}
const PPPortInfo pp_info_func_800DE45C = { "func_800DE45C", 0x800DE45Cu, "", 'v', 32, pp_thunk_func_800DE45C, 'g' };
