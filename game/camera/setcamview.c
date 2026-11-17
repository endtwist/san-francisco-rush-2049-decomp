/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : setcamview   ROM addr 0x800EB028   size 1640 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              setcamview); no C existed anywhere.
 *   what     : per-entity camera update. cam = 0x80150B70 + e[0x35C]*0x98 gets the
 *              entity position (+0.25 y), then an 11-way switch on e[0x35D]
 *              (jump table 0x8012451C) runs one camera mode (chase / free-look with
 *              damped velocity / spline modes 0x800E8F10..0x800EA3F4), updating the
 *              camera matrix (math_utility) and eye (cam+0x24). Returns nothing.
 *   floats   : every constant is loaded from its ROM literal (0x80110688.., 0x80124548..)
 *              exactly as the code does; add.s operand order kept.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

#define CALL4(addr, lab, a, b, c, d) pp_call_v(addr, "iiii", lab, 4, pp_ai(a), pp_ai(b), pp_ai(c), pp_ai(d))
#define CALL3(addr, lab, a, b, c) pp_call_v(addr, "iii", lab, 3, pp_ai(a), pp_ai(b), pp_ai(c))
#define CALL2(addr, lab, a, b) pp_call_v(addr, "ii", lab, 2, pp_ai(a), pp_ai(b))

static void w2_mu(u32 a, u32 b) { CALL2(0x8008D6B0u, "math_utility", a, b); }
static void w2_xf(u32 in, u32 out, u32 m) { CALL3(0x8009E820u, "vec3_mul_mat3", in, out, m); }
static void w2_ei(u32 a, u32 b) { CALL2(0x800C69C0u, "entity_iterate", a, b); }
/* cam eye += xf result (sp+0x40), operand order out + eye */
static void w2_add_eye(u32 cam, u32 v)
{
    pp_st_f32(cam + 0x24, pp_ld_f32(v + 0) + pp_ld_f32(cam + 0x24));
    pp_st_f32(cam + 0x28, pp_ld_f32(v + 4) + pp_ld_f32(cam + 0x28));
    pp_st_f32(cam + 0x2C, pp_ld_f32(v + 8) + pp_ld_f32(cam + 0x2C));
}
static void w2_eye_from_84(u32 cam)
{
    f32 x = pp_ld_f32(cam + 0x84), y = pp_ld_f32(cam + 0x88), z = pp_ld_f32(cam + 0x8C);
    pp_st_f32(cam + 0x24, x); pp_st_f32(cam + 0x28, y); pp_st_f32(cam + 0x2C, z);
}
static void w2_save_eye(u32 cam, u32 v)
{
    f32 x = pp_ld_f32(cam + 0x24), y = pp_ld_f32(cam + 0x28), z = pp_ld_f32(cam + 0x2C);
    pp_st_f32(v + 0, x); pp_st_f32(v + 4, y); pp_st_f32(v + 8, z);
}

void pp_setcamview(u32 e);

/* setcamview @ 0x800EB028: hand decompiled (wave2/loop) */
void pp_setcamview(u32 e)
{
    PP_FRAME(_fp, 0x60);
    u32 out = _fp + 0x40, v = _fp + 0x4C;
    u32 pl = 0x8014A250u + (u32)(pp_ld_s8(e + 0x35B) * 0x808);
    s32 ci = pp_ld_s8(e + 0x35C);
    u32 cam = 0x80150B70u + (u32)(ci * 0x98);
    pp_st_f32(cam + 0x24, pp_ld_f32(e + 8));
    pp_st_f32(cam + 0x28, pp_ld_f32(e + 0xC));
    pp_st_f32(cam + 0x2C, pp_ld_f32(e + 0x10));
    pp_st_f32(cam + 0x28, pp_ld_f32(cam + 0x28) + 0.25f);
    switch (pp_ld_u8(e + 0x35D)) {
    case 0: {
        CALL3(0x800E8CB8u, "car_matrix_frame_scale", e, cam + 0x24, e + 0x50);
        pp_st_f32(v + 0, 0.0f);
        f32 h = pp_call_f(0x800EAFDCu, "i", "view1_suscomp_offset", 1, pp_ai(pl));
        pp_st_f32(v + 4, h + pp_ld_f32(0x80110688u));
        pp_st_f32(v + 8, pp_ld_f32(0x8011068Cu));
        w2_mu(e + 0x2C, cam);
        w2_xf(v, out, cam);
        w2_add_eye(cam, out);
        break;
    }
    case 1: {
        pp_call_v(0x8000BD90u, "i", "osStopThread", 1, pp_ai(0x80034840u));
        f32 k = pp_ld_f32(0x80124548u), lo = pp_ld_f32(0x8012454Cu), hi = pp_ld_f32(0x80124550u);
        for (u32 j = 0; j < 16; j += 8) {
            u32 p = pl + j;
            if (hi < pp_ld_f32(p + 0x160)) pp_st_f32(p + 0x160, hi);
            if (pp_ld_f32(p + 0x16C) < lo) pp_st_f32(p + 0x16C, lo);
            if (hi < pp_ld_f32(p + 0x148)) pp_st_f32(p + 0x148, hi);
            if (pp_ld_f32(p + 0x154) < lo) pp_st_f32(p + 0x154, lo);
            pp_st_f32(v + j, pp_ld_f32(p + 0x160) * k);
            pp_st_f32(v + j, pp_ld_f32(v + j) + pp_ld_f32(p + 0x16C) * k);
            f32 a = pp_ld_f32(p + 0x148);
            pp_st_f32(p + 0x160, 0.0f);
            pp_st_f32(p + 0x16C, 0.0f);
            pp_st_f32(v + j, pp_ld_f32(v + j) + a * k);
            pp_st_f32(v + j, pp_ld_f32(v + j) + pp_ld_f32(p + 0x154) * k);
            pp_st_f32(p + 0x148, 0.0f);
            pp_st_f32(p + 0x154, 0.0f);
        }
        pp_call_v(0x80007080u, "i", "func_80007080", 1, pp_ai(0x80034840u));
        f32 d = pp_ld_f32(0x8011069Cu), nd = 1.0f - d;
        u32 vel = 0x801526A8u + (u32)(ci * 12);
        for (u32 j = 0; j < 16; j += 8) {
            f32 a = pp_ld_f32(v + j) * nd;
            pp_st_f32(vel + j, a + pp_ld_f32(vel + j) * d);
        }
        pp_st_f32(vel + 4, pp_ld_f32(vel + 4) * pp_ld_f32(0x801106A0u) - pp_ld_f32(cam + 0x90));
        pp_st_f32(v + 0, pp_ld_f32(0x80110690u) - pp_ld_f32(vel + 0));
        pp_st_f32(v + 4, pp_ld_f32(0x80110694u) - pp_ld_f32(vel + 4));
        pp_st_f32(v + 8, pp_ld_f32(0x80110698u) - pp_ld_f32(vel + 8));
        w2_mu(e + 0x50, cam);
        w2_xf(v, out, cam);
        f32 y = pp_ld_f32(out + 4);
        if (y < 0.0f) pp_st_f32(cam + 0x28, pp_ld_f32(cam + 0x28) - y * pp_ld_f32(0x80124554u));
        CALL3(0x800E8CB8u, "car_matrix_frame_scale", e, cam + 0x24, cam);
        w2_add_eye(cam, out);
        break;
    }
    case 2: case 3:
        w2_save_eye(cam, v);
        CALL2(0x800EA3F4u, "View3Cam", e, cam + 0x24);
        w2_mu(cam + 0x60, cam);
        w2_eye_from_84(cam);
        if (pp_ld_s16(pl + 0x6C4) < 0) w2_ei(cam + 0x24, v);
        break;
    case 10:
        w2_save_eye(cam, v);
        CALL4(0x800EA2DCu, "UpdateCarObj", e, cam + 0x24, e + 0x50, v);
        w2_mu(cam + 0x60, cam);
        w2_eye_from_84(cam);
        w2_ei(cam + 0x24, v);
        break;
    case 8:
        w2_save_eye(cam, v);
        CALL4(0x800EA2DCu, "UpdateCarObj", e, cam + 0x24, e + 0x50, v);
        w2_mu(cam + 0x60, cam);
        w2_eye_from_84(cam);
        break;
    case 4:
        CALL3(0x800EA108u, "DeathCam", e, cam + 0x24, e + 0x50);
        w2_eye_from_84(cam);
        w2_mu(cam + 0x60, cam);
        w2_ei(cam + 0x24, e + 8);
        break;
    case 5:
        CALL3(0x800E9E2Cu, "circle_camera_around_car", e, cam + 0x24, e + 0x50);
        w2_eye_from_84(cam);
        w2_mu(cam + 0x60, cam);
        break;
    case 6:
        CALL4(0x800E9C70u, "fix_camera_in_space", 2, e, cam + 0x24, e + 0x50);
        w2_eye_from_84(cam);
        w2_mu(cam + 0x60, cam);
        break;
    case 7:
        CALL4(0x800E95DCu, "steady_move_cam", 2, e, cam + 0x24, e + 0x50);
        w2_eye_from_84(cam);
        w2_mu(cam + 0x60, cam);
        break;
    case 9:
        CALL4(0x800E8F10u, "cam_path_follow", 2, e, cam + 0x24, e + 0x50);
        w2_eye_from_84(cam);
        w2_mu(cam + 0x60, cam);
        break;
    default:
        break;
    }
}

PPRet pp_thunk_setcamview(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_setcamview(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_setcamview = { "setcamview", 0x800EB028u, "i", 'v', 32, pp_thunk_setcamview, 'o' };
