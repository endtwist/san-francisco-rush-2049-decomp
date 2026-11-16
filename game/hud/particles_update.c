/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : particles_update   ROM addr : 0x800B7A40   size: 1464 bytes
 *   source   : hand-decompiled from the ROM disassembly. The inventory name is a guess:
 *              the src/game drafts (a generic particle integrator) describe a different
 *              function and fail on every real state (243-261 bytes differ).
 * Fix (harvest10 render, docs/080 sec 6): the per-player camera record was 0x80150B70 + p*184; the ROM
 *   computes p*152 (0x800B7B5C sll 2 / addu / sll 2 / subu / sll 3 = 19*8*p; the camera array stride 0x98,
 *   as battle_hud2.c and the generated track ports). Player >= 1 icons differed (3P/4P entry captures
 *   render_3p/render_4p particles_update_0..3: 176 bytes at 0x80154214.., player 1's icon record).
 * Per-frame task handler (arg = task record, unused; returns 1): for each of the
 * 0x80151AD0 players and each of 2 HUD icons (records of 52 bytes at 0x801541A8 +
 * player*104), lazily builds the icon's model (string_copy_format / func_8008E26C /
 * model_data_load, scale 10.0 into the 68-byte model table at 0x8012E710), positions
 * it (func_8008B32C, func_80090E9C, car_lights_render at the per-player screen anchor
 * from 0x80115E28 / 0x80394050 in mode 4) and, when 0x80146113 is set and the player
 * has not finished, draws its count (func_800B78F0 -> "%d" via fcvt_wrapper ->
 * state_utility twice: shadow + text). Wrapped in the 0x801461D0 queue lock and
 * render_helper(0) / render_helper(-1). */
#include "pp_rt.h"

#define NPLAYERS 0x80151AD0u

static u32 anchor_base(void)
{
    return pp_ld_s32(0x8014A110u) == 4 ? 0x80394050u : 0x80115E28u;
}
static s32 step_y(s32 n) { return n == 1 ? 15 : n == 2 ? 12 : 8; }

s32 pp_particles_update(s32 arg0)
{
    PP_FRAME(fp, 0x100);
    (void)arg0;
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    s32 n0 = pp_ld_s16(NPLAYERS);
    pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(n0 == 1 ? 10 : 12));
    pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    pp_st_u32(0x80118E20u, 0);
    pp_st_u32(0x80118E24u, 1);
    if (pp_ld_s16(NPLAYERS) > 0) {
        f32 f26 = pp_ld_f32(0x80123DD8u), f20 = pp_ld_f32(0x80123DDCu);
        s32 p = 0;
        do {
            u32 icons = 0x801541A8u + (u32)p * 104u;
            u32 sp6c = 0x80150B70u + (u32)p * 152u;   /* camera record, stride 0x98 (ROM 0x800B7B5C..7B88: ((p*5)*4 - p)*8) */
            s32 k = 0;
            do {
                u32 s0p = icons + (u32)k * 52u;
                if (pp_ld_s16(s0p) == -1) {
                    pp_st_u32(fp + 0xE8, pp_ld_u32(0x801161BCu));
                    pp_st_u32(fp + 0xEC, pp_ld_u32(0x801161C0u));
                    s32 a2 = (s8)(pp_ld_u8(0x80140BDCu) - 1);
                    u32 v = pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4,
                                      pp_ai(pp_ld_u32(fp + 0xE8 + (u32)k * 4u)), pp_ai(0), pp_ai((u32)a2), pp_ai(1));
                    v = pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai(v), pp_ai(s0p + 4), pp_ai((u32)-1), pp_ai(0));
                    pp_st_u16(s0p, (u16)v);
                    pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(s32)pp_ld_s16(s0p)), pp_ai(1), pp_ai(15));
                    pp_st_f32(0x8012E710u + (u32)(s32)pp_ld_s16(s0p) * 68u, 10.0f);
                }
                s32 m = pp_ld_s16(0x8014A108u);
                f32 sc = (m == 1 || m == 2) ? f20 : f26;
                pp_call_v(0x8008B32Cu, "iif", "func_8008B32C", 3, pp_ai(sp6c), pp_ai(s0p + 4), pp_af(sc));
                pp_call_v(0x80090E9Cu, "fi", "func_80090E9C", 2, pp_af(pp_ld_f32(0x80116178u)), pp_ai(s0p + 4));
                {
                    u32 base = anchor_base();
                    s32 n = pp_ld_s16(NPLAYERS);
                    u32 a0 = (u32)(n << 5) + (u32)p * 8u + base;
                    pp_st_u16(fp + 0xFC, (u16)pp_ld_u32(a0 - 0x20));
                    pp_st_u16(fp + 0xFE, (u16)((u32)step_y(n) * (u32)k + pp_ld_u32(a0 - 0x1C)));
                }
                pp_call_v(0x800A6094u, "iiifi", "car_lights_render", 5, pp_ai((u32)p), pp_ai(fp + 0xFC), pp_ai(sp6c),
                          pp_af(2.0f), pp_ai(s0p + 0x28));
                if (pp_ld_s8(0x80146113u) != 0 && pp_ld_s8(0x80152907u + (u32)p * 952u) != 1) {
                    pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(s32)pp_ld_s16(s0p)), pp_ai(0),
                              pp_ai(pp_ld_u32(0x80114C48u + (u32)p * 4u)));
                    u32 base = anchor_base();
                    s32 n = pp_ld_s16(NPLAYERS);
                    u32 a0 = (u32)(n << 5) + (u32)p * 8u + base;
                    s32 x = (s16)((n == 1 ? 12 : 8) + pp_ld_s32(a0 - 0x20));
                    s32 y = (s16)((u32)step_y(n) * (u32)k + pp_ld_u32(a0 - 0x1C));
                    s32 k1 = k + 1;
                    u32 cnt = pp_call_i(0x800B78F0u, "ii", "func_800B78F0", 2, pp_ai((u32)p), pp_ai((u32)k1));
                    pp_call_v(0x800B4360u, "iii", "fcvt_wrapper", 3, pp_ai(fp + 0xF4), pp_ai(0x80120E2Cu), pp_ai(cnt));
                    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(0));
                    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)(x + 1)),
                              pp_ai((u32)(s32)(s16)(y + 1)), pp_ai(fp + 0xF4));
                    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(1));
                    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)x), pp_ai((u32)y), pp_ai(fp + 0xF4));
                    k = (s16)k1;
                } else {
                    pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(s32)pp_ld_s16(s0p)), pp_ai(1), pp_ai(15));
                    k = (s16)(k + 1);
                }
            } while (k < 2);
            p = (s16)(p + 1);
        } while (p < pp_ld_s16(NPLAYERS));
        pp_st_u32(0x80118E20u, 0);
    }
    pp_st_u32(0x80118E24u, 3);
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_particles_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_particles_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_particles_update = { "particles_update", 0x800B7A40u, "i", 'i', 32, pp_thunk_particles_update, 'o' };
