/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : hud_setup
 *   ROM addr : 0x800C8B8C   size: 1048 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/tiny_A128/hud_setup.c : hud_setup (attempt, slice)
 *   oracle   : PASS 20/20 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_hud_setup(s32 mode, u8 voices, u8 music, s32 config, s32 additional, s32 parameter5, s32 parameter6, s32 parameter7);

/* hud_setup @ 0x800C8B8C: mechanically ported by port.py */
void pp_hud_setup(s32 mode, u8 voices, u8 music, s32 config, s32 additional, s32 parameter5, s32 parameter6, s32 parameter7)
{
    {
        s32 old = (s32)(0);
        s32 index;
        s32 power;
        s32 limit;
        u32 offset;
        u32 slot;
        if (pp_ld_s8(0x8011023Cu))
            {
                (old = (s32)(1));
                if (((pp_ld_s32(0x80146200u) == ((s32)(voices))) && (pp_ld_s32(0x80149410u) == ((s32)(music)))))
                    return;
                pp_call_v(0x800C8918u, "", "func_800C8918", 0);
            }
        pp_st_s32(0x80146200u, ((s32)(voices)));
        pp_st_s32(0x80149410u, ((s32)(music)));
        (slot = (u32)(0x80142DD8u));
        do
            {
                pp_st_s8((slot + 3 /*Slot24.used*/), ((s8)(0)));
                ({ u32 _o = slot; slot += 24u; _o; });
            }
        while ((slot < ((u32)(0x801439D8u))));
        if ((!pp_ld_s8(0x80110274u)))
            {
                pp_st_s8(0x80110274u, ((s8)(1)));
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(0x80142768u)), pp_ai((u32)(1)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
            }
        pp_call_v(0x800A5D34u, "iii", "car_shadow_render", 3, pp_ai((u32)(((u8)(mode)))), pp_ai((u32)(voices)), pp_ai((u32)(music)));
        if ((!old))
            {
                pp_call_v(0x80006F30u, "iiiiii", "osCreateThread", 6, pp_ai((u32)(0x80034F00u)), pp_ai((u32)(10)), pp_ai((u32)(0x800992ACu)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(0x800339F0u)))), pp_ai((u32)(10)));
                pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai((u32)(0x80034F00u)));
            }
        (limit = (s32)(pp_ld_s32(0x80146200u)));
        pp_st_s32(0x80110264u, (((limit * 2) < 64) ? (limit * 2) : 64));
        (limit = (s32)((s32)limit + (s32)(additional)));
        pp_st_s32(0x80110264u, ((limit < pp_ld_s32(0x80110264u)) ? pp_ld_s32(0x80110264u) : limit));
        pp_st_u32(0x80110244u, ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)((pp_ld_s32(0x80110264u) * 68)))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(((u32)(pp_ld_u32(0x80110244u))))), pp_ai((u32)(0)));
        (limit = (s32)(pp_ld_s32(0x80110264u)));
        do
            {
                pp_st_s8((0x80143FF8u + 1 /*List16.enabled*/), ((s8)(1)));
                pp_st_s8((0x80143FF8u + 0 /*List16.type*/), ((s8)(0)));
                pp_st_u32((0x80143FF8u + 8 /*List16.first*/), ((u32)(0)));
                pp_st_u32((0x80143FF8u + 12 /*List16.word12*/), ((u32)(0)));
                pp_st_u32((0x80143FF8u + 4 /*List16.word4*/), ((u32)(0)));
            }
        while (0);
        do
            {
                pp_st_s8((0x80144020u + 1 /*List16.enabled*/), ((s8)(1)));
                pp_st_s8((0x80144020u + 0 /*List16.type*/), ((s8)(0)));
                pp_st_u32((0x80144020u + 8 /*List16.first*/), ((u32)(0)));
                pp_st_u32((0x80144020u + 12 /*List16.word12*/), ((u32)(0)));
                pp_st_u32((0x80144020u + 4 /*List16.word4*/), ((u32)(0)));
            }
        while (0);
        do
            {
                pp_st_s8((0x80144C50u + 1 /*List16.enabled*/), ((s8)(1)));
                pp_st_s8((0x80144C50u + 0 /*List16.type*/), ((s8)(0)));
                pp_st_u32((0x80144C50u + 8 /*List16.first*/), ((u32)(0)));
                pp_st_u32((0x80144C50u + 12 /*List16.word12*/), ((u32)(0)));
                pp_st_u32((0x80144C50u + 4 /*List16.word4*/), ((u32)(0)));
            }
        while (0);
        pp_st_u32(0x80110248u, pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)((limit * 12)))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(pp_ld_u32(0x80110248u))), pp_ai((u32)(0)));
        pp_st_u32((0x80143F58u + 0 /*Policy12.callback*/), 0x8009539Cu);
        pp_st_u32((0x80143F58u + 8 /*Policy12.word8*/), ((u32)(0)));
        pp_st_u32((0x80143F58u + 4 /*Policy12.word4*/), ((u32)(0)));
        pp_st_u32(0x80110250u, ((u32)(0)));
        pp_st_s32(0x8011024Cu, 0);
        for (((index = (s32)(0)), (offset = (u32)(((u32)(0))))); (index < pp_ld_s32(0x80110264u)); ((index++), (offset = (u32)((u32)offset + (u32)(((u32)(68)))))))
            {
                pp_st_s32(((((u32)((((u32)(((u32)(pp_ld_u32(0x80110244u)))) + (u32)(offset) * 1u))))) + 12 /*Record68.index*/), index);
                pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80143FF8u)), pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(0x80110244u)))) + (u32)(offset) * 1u))))), pp_ai((u32)(pp_ld_u32((0x80143FF8u + 8 /*List16.first*/)))));
                pp_st_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x80110244u)))) + (u32)(offset) * 1u))))) + 8 /*Record68.owner*/), 0x80143FF8u);
            }
        (power = (s32)(((s32)pp_call_i(0x800C8738u, "i", "func_800C8738", 1, pp_ai((u32)(pp_ld_s32(0x80110264u)))))));
        (limit = (s32)((1 << power)));
        pp_st_s32(0x801461F8u, power);
        if ((limit < pp_ld_s32(0x80110264u)))
            {
                pp_st_s32(0x801461F8u, (power + 1));
                (limit = (s32)((1 << ((power + 1)))));
            }
        pp_st_s32(0x80146204u, (limit - 1));
        pp_st_u32(0x80110270u, ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(360))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(((u32)(pp_ld_u32(0x80110270u))))), pp_ai((u32)(0)));
        do
            {
                pp_st_s8((0x80149808u + 1 /*List16.enabled*/), ((s8)(1)));
                pp_st_s8((0x80149808u + 0 /*List16.type*/), ((s8)(0)));
                pp_st_u32((0x80149808u + 8 /*List16.first*/), ((u32)(0)));
                pp_st_u32((0x80149808u + 12 /*List16.word12*/), ((u32)(0)));
                pp_st_u32((0x80149808u + 4 /*List16.word4*/), ((u32)(0)));
            }
        while (0);
        do
            {
                pp_st_s8((0x80149860u + 1 /*List16.enabled*/), ((s8)(1)));
                pp_st_s8((0x80149860u + 0 /*List16.type*/), ((s8)(0)));
                pp_st_u32((0x80149860u + 8 /*List16.first*/), ((u32)(0)));
                pp_st_u32((0x80149860u + 12 /*List16.word12*/), ((u32)(0)));
                pp_st_u32((0x80149860u + 4 /*List16.word4*/), ((u32)(0)));
            }
        while (0);
        for (((index = (s32)(0)), (offset = (u32)(((u32)(0))))); (index != 6); ((index++), (offset = (u32)((u32)offset + (u32)(((u32)(60)))))))
            {
                pp_st_s32(((((u32)((((u32)(((u32)(pp_ld_u32(0x80110270u)))) + (u32)(offset) * 1u))))) + 8 /*Record60.index*/), index);
                pp_st_u8(((((u32)((((u32)(((u32)(pp_ld_u32(0x80110270u)))) + (u32)(offset) * 1u))))) + 12 /*Record60.active*/), ((u8)(1)));
                pp_st_u8(((((u32)((((u32)(((u32)(pp_ld_u32(0x80110270u)))) + (u32)(offset) * 1u))))) + 13 /*Record60.unused*/), ((u8)(0)));
                pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80149808u)), pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(0x80110270u)))) + (u32)(offset) * 1u))))), pp_ai((u32)(pp_ld_u32((0x80149808u + 8 /*List16.first*/)))));
            }
        pp_call_v(0x800C84FCu, "iiiii", "hud_speed_display", 5, pp_ai((u32)(config)), pp_ai((u32)(additional)), pp_ai((u32)(parameter5)), pp_ai((u32)(parameter6)), pp_ai((u32)(parameter7)));
        pp_st_s8(0x8011023Cu, ((s8)(1)));
    }
}

PPRet pp_thunk_hud_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hud_setup((s32)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i, (s32)a[7].v.i);
    return r;
}
const PPPortInfo pp_info_hud_setup = { "hud_setup", 0x800C8B8Cu, "iiiiiiii", 'v', 32, pp_thunk_hud_setup, 'g' };
