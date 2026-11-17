/* game/race/race_car_reset_check.c — HAND FIX of the chosen attempt (wave-2 ui).
 *   ROM addr : 0x800CF69C   size: 1548 bytes   (name is the decomp's; the code is the per-frame
 *              car reset check run from race_frame_update 0x800FA9B4: fell below y = -190,
 *              stuck/wrong-way timer, then car_place_on_path / car_respawn_start re-placement)
 *   started from: attempt SFRush2049-decomp/cloud/work/near_miss_B100/menu_controller_remap_counters.c
 *              (slice; the generated file this replaces), ONE fix:
 *   fix      : the car loop bound. ROM 0x800CF744 lui v1,0x8015 / 0x800CF748 lb v1,0x2744(v1):
 *              the car count is the s8 at 0x80152744 (the same count players_frame_update,
 *              camera_race_setup and race_drone_catchup read). The attempt read 0x80152544,
 *              which is 0 on every race state, so the whole per-car loop never ran: no car was
 *              ever reset. Found by tools/port/newcaps.py on the emulator states
 *              dumps/physai/walls/{battle1,battle4,track2}_* (docs/059 sec. 14): REF writes 38 B
 *              (vehicle+1740 state = 1, then 0x800C54F0's re-placement), the attempt wrote 0.
 *   fix 2    : (harvest10 walls, docs/080 sec 6) the per-player respawn-heading target point when the
 *              car's route segment (model+0xFA) is >= 0: the ROM reads the child route's point array at
 *              +0xC of the 16-byte child record (0x800CFB58 lw t8,0xc(s5=0x801407F0); 0x800CFB68 /
 *              0x800CFB90 / 0x800CFBB4 lw tN,0xc(v0)); the attempt read +4, i.e. a wrong pointer (CAND
 *              faulted at 0xFF00011A.. on 6 real entry captures in walls_t2/t4/t5/t6/walls_carcar;
 *              REF writes Model952+868 (angle)). Only the child path; the seg < 0 path (+4 of the root
 *              0x801407F0, 0x800CFBE0 lw t0,4(s5)) was right.
 *   validation: game/tests/oracle_ui/test.sh (+ test/cases_gate_newcaps.txt), ROM-vs-C.
 * Copied to gen/ by tools/port2/ui/choose.py (overrides win). */
#include "pp_rt.h"

void pp_race_car_reset_check(void);

/* menu_controller_remap @ 0x800CF69C: mechanically ported by port.py */
void pp_race_car_reset_check(void)
{
    PP_FRAME(_fp, 32);
    {
        u32 vehicle;
        u32 model;
        u32 input;
        s16 reset_index;
        s16 car_index;
        s16 player_index;
        s16 owner;
        s16 force;
        s16 j;
        s32 factor;
        if (pp_ld_f32(0x801543CCu) < 5.0f)
            {
                for (reset_index = 0; reset_index < 6; reset_index++)
                    {
                        pp_st_f32(0x8014A250u + (u32)reset_index * 2056u + 2008 /*Vehicle2056.timer*/, 0.0f);
                        pp_st_f32(0x80152818u + (u32)reset_index * 952u + 832 /*Model952.start*/, 0.0f);
                        pp_st_f32(0x80152818u + (u32)reset_index * 952u + 868 /*Model952.angle*/, 0.0f);
                    }
                return;
            }
        for (car_index = 0; car_index < pp_ld_s8(0x80152744u) /* ROM 0x800CF748 lb v1,0x2744(0x80150000) */; car_index++)
            {
                owner = pp_ld_s16(0x8014A250u + (u32)car_index * 2056u + 1990 /*Vehicle2056.owner*/);
                vehicle = 0x8014A250u + (u32)owner * 2056u;
                model = 0x80152818u + (u32)owner * 952u;
                if (!pp_ld_s16(vehicle + 1994 /*Vehicle2056.special*/) && pp_ld_u8(0x80153E88u + (u32)owner * 8u + 7 /*Config8.mode*/) != 6)
                    continue;
                force = pp_ld_s16(vehicle + 2016 /*Vehicle2056.force*/);
                if (pp_ld_f32(model + 8 /*Model952.position*/ + 4 /*Vec3.y*/) < -1.9e2f && !pp_ld_s8(model + 857 /*Model952.active*/) && !pp_ld_s8(model + 856 /*Model952.clear*/) && pp_ld_s16(vehicle + 1732 /*Vehicle2056.phase*/) == -1)
                    {
                        pp_st_s8(vehicle + 1740 /*Vehicle2056.state*/, 1);
                        pp_call_v(0x800C54F0u, "ii", "car_respawn_start", 2, pp_ai((u32)pp_ld_s16(vehicle + 1990 /*Vehicle2056.owner*/)), pp_ai(0));
                        return;
                    }
                if (pp_ld_s32(0x8014A110u) == 4 || pp_ld_s32(0x8014A110u) == 5 || pp_ld_s32(0x8014A110u) == 6)
                    continue;
                if ((pp_ld_u32(0x801174B4u) & 4194312) && pp_ld_s32(0x8014A110u) != 1 && !pp_ld_s8(0x801403D0u) && !pp_ld_s8(0x80152718u) && !pp_ld_s8(0x8013FECBu) && pp_ld_s8(model + 239 /*Model952.marker*/) != 1 && (s32)pp_call_i(0x800CF604u, "i", "race_car_tracked", 1, pp_ai((u32)pp_ld_s16(vehicle + 1990 /*Vehicle2056.owner*/))) && pp_ld_f32(vehicle + 2028 /*Vehicle2056.update*/) > pp_ld_f32(0x80124124u) && (pp_ld_f32(vehicle + 1008 /*Vehicle2056.speed*/) < 25.0f || force))
                    {
                        if (!force)
                            {
                                if (pp_ld_f32(vehicle + 2008 /*Vehicle2056.timer*/) == 0.0f)
                                    pp_st_f32(vehicle + 2008 /*Vehicle2056.timer*/, pp_ld_f32(vehicle + 1812 /*Vehicle2056.clock*/));
                                else
                                    {
                                        input = 0x8014A118u + (u32)owner * 76u;
                                        factor = 1;
                                        if (pp_ld_u32(input + 44 /*Input76.mask*/) & pp_ld_u32(input + 8 /*Input76.pressed*/))
                                            factor = 2;
                                        if (factor == 4)
                                            pp_st_f32(vehicle + 2008 /*Vehicle2056.timer*/, pp_ld_f32(vehicle + 1812 /*Vehicle2056.clock*/));
                                        else
                                            if (6.0f * (f32)factor < pp_ld_f32(vehicle + 1812 /*Vehicle2056.clock*/) - pp_ld_f32(vehicle + 2008 /*Vehicle2056.timer*/))
                                                force = 1;
                                    }
                            }
                        if (force)
                            {
                                pp_call_v(0x800C4F68u, "iii", "car_place_on_path", 3, pp_ai(2), pp_ai(vehicle), pp_ai(1));
                                pp_st_s8(model + 856 /*Model952.clear*/, 2);
                                pp_st_s8(model + 857 /*Model952.active*/, -1);
                                pp_st_f32(vehicle + 2008 /*Vehicle2056.timer*/, 0.0f);
                                pp_st_s8(vehicle + 1740 /*Vehicle2056.state*/, 1);
                            }
                    }
                else
                    pp_st_f32(vehicle + 2008 /*Vehicle2056.timer*/, 0.0f);
            }
        for (player_index = 0; player_index < pp_ld_s16(0x8014A108u); player_index++)
            {
                owner = pp_ld_u8(0x8014A118u + (u32)player_index * 76u + 0 /*Input76.player*/);
                model = 0x80152818u + (u32)owner * 952u;
                vehicle = 0x8014A250u + (u32)owner * 2056u;
                if (pp_ld_f32(model + 256 /*Model952.progress*/) > pp_ld_f32(model + 260 /*Model952.previous*/))
                    {
                        pp_st_f32(model + 832 /*Model952.start*/, 0.0f);
                        pp_st_f32(model + 260 /*Model952.previous*/, pp_ld_f32(model + 256 /*Model952.progress*/));
                        pp_st_f32(model + 868 /*Model952.angle*/, 0.0f);
                        continue;
                    }
                if (!(s32)pp_call_i(0x800CF604u, "i", "race_car_tracked", 1, pp_ai((u32)pp_ld_s16(vehicle + 1990 /*Vehicle2056.owner*/))))
                    {
                        pp_st_f32(model + 832 /*Model952.start*/, 0.0f);
                        pp_st_f32(model + 868 /*Model952.angle*/, 0.0f);
                        continue;
                    }
                if (pp_ld_f32(model + 832 /*Model952.start*/) == 0.0f)
                    {
                        pp_st_f32(model + 832 /*Model952.start*/, pp_ld_f32(vehicle + 1812 /*Vehicle2056.clock*/));
                        continue;
                    }
                if (!(2.0f < pp_ld_f32(vehicle + 1812 /*Vehicle2056.clock*/) - pp_ld_f32(model + 832 /*Model952.start*/)))
                    continue;
                pp_st_s32(_fp + 24, pp_ld_s16(model + 250 /*Model952.segment*/));
                pp_st_s32(_fp + 28, pp_ld_s16(model + 252 /*Model952.point*/));
                for (j = 0; j < 5; j++)
                    pp_call_v(0x800B9F60u, "iiii", "race_road_next", 4, pp_ai((u32)pp_ld_s32(_fp + 24)), pp_ai((u32)pp_ld_s32(_fp + 28)), pp_ai(_fp + 24), pp_ai(_fp + 28));
                if (pp_ld_s32(_fp + 24) >= 0)
                    {
                        pp_st_f32(_fp + 0 + 0 /*Vec3.x*/, (f32)(s32)pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*Route16.children*/) + (u32)pp_ld_s32(_fp + 24) * 16u + 12 /*child Route16 +0xC: ROM 0x800CFB68/90/B4 lw tN,0xc(v0)*/) + (u32)pp_ld_s32(_fp + 28) * 6u + 0 /*Point6.x*/) - pp_ld_f32(model + 8 /*Model952.position*/ + 0 /*Vec3.x*/));
                        pp_st_f32(_fp + 0 + 4 /*Vec3.y*/, (f32)(s32)pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*Route16.children*/) + (u32)pp_ld_s32(_fp + 24) * 16u + 12 /*child Route16 +0xC: ROM 0x800CFB68/90/B4 lw tN,0xc(v0)*/) + (u32)pp_ld_s32(_fp + 28) * 6u + 2 /*Point6.y*/) - pp_ld_f32(model + 8 /*Model952.position*/ + 4 /*Vec3.y*/));
                        pp_st_f32(_fp + 0 + 8 /*Vec3.z*/, (f32)(s32)pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*Route16.children*/) + (u32)pp_ld_s32(_fp + 24) * 16u + 12 /*child Route16 +0xC: ROM 0x800CFB68/90/B4 lw tN,0xc(v0)*/) + (u32)pp_ld_s32(_fp + 28) * 6u + 4 /*Point6.z*/) - pp_ld_f32(model + 8 /*Model952.position*/ + 8 /*Vec3.z*/));
                    }
                else
                    {
                        pp_st_f32(_fp + 0 + 0 /*Vec3.x*/, (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*Route16.points*/) + (u32)pp_ld_s32(_fp + 28) * 6u + 0 /*Point6.x*/) - pp_ld_f32(model + 8 /*Model952.position*/ + 0 /*Vec3.x*/));
                        pp_st_f32(_fp + 0 + 4 /*Vec3.y*/, (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*Route16.points*/) + (u32)pp_ld_s32(_fp + 28) * 6u + 2 /*Point6.y*/) - pp_ld_f32(model + 8 /*Model952.position*/ + 4 /*Vec3.y*/));
                        pp_st_f32(_fp + 0 + 8 /*Vec3.z*/, (f32)(s32)pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*Route16.points*/) + (u32)pp_ld_s32(_fp + 28) * 6u + 4 /*Point6.z*/) - pp_ld_f32(model + 8 /*Model952.position*/ + 8 /*Vec3.z*/));
                    }
                pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(model + 44 /*Model952.basis*/));
                pp_st_f32(model + 868 /*Model952.angle*/, pp_call_f(0x8008C768u, "ff", "atan2f", 2, pp_af(pp_ld_f32(_fp + 12 + 0 /*Vec3.x*/)), pp_af(pp_ld_f32(_fp + 12 + 8 /*Vec3.z*/))));
            }
    }
}

PPRet pp_thunk_race_car_reset_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_car_reset_check();
    return r;
}
const PPPortInfo pp_info_race_car_reset_check = { "race_car_reset_check", 0x800CF69Cu, "", 'v', 32, pp_thunk_race_car_reset_check, 'g' };
