/*
 * fe_ui_core — hand ports of two main-segment UI helpers used by every front-end draw function.
 *
 * fe_mtx3_mul_vec_800A61B0 (mtx3_mul_vec) computes out = M * v for a 3x3 row-major f32 matrix, adding in the ROM's order. fe_title_pos_calc_800A6244
 * (title_pos_calc) projects a 3D UI node to screen space: a0 is the screen index (record 0x8017A510 + 0x48 * i), a1 the node vector, a2 the graphics state
 * (camera matrix +0x00, camera position +0x24), a3 an optional camera-space output, and the first stack argument receives the s16 screen x, y, clamped to s16 with
 * the limits -32768.0 and the floats at 0x80123BD4 / 0x80123BD8.
 *
 * ROM: 0x800A61B0 (148 bytes)  mtx3_mul_vec
 * ROM: 0x800A6244 (448 bytes)  title_pos_calc
 */
#include "fe_native.h"

/* mtx3_mul_vec — 0x800A61B0 (main, 148 B, leaf).
 * out = M * v, M = 3x3 row-major f32 at m. The addition order below is the
 * ROM's exact order (each line = mul.s, mul.s, mul.s, add.s, add.s).
 * Validation: test/fe_diff.c "ui_mtx3" + every title_pos_calc scenario. */
void fe_mtx3_mul_vec_800A61B0(u32 v, u32 out, u32 m)
{
    f32 v0 = fe_rf32(v), v1 = fe_rf32(v + 4), v2 = fe_rf32(v + 8);
    f32 a, b, c;
    a = v0 * fe_rf32(m + 0x00); b = v1 * fe_rf32(m + 0x04); c = fe_rf32(m + 0x08) * v2;
    fe_wf32(out + 0, c + (a + b));
    v0 = fe_rf32(v); v1 = fe_rf32(v + 4); v2 = fe_rf32(v + 8);
    a = v0 * fe_rf32(m + 0x0C); b = v1 * fe_rf32(m + 0x10); c = fe_rf32(m + 0x14) * v2;
    fe_wf32(out + 4, c + (a + b));
    v0 = fe_rf32(v); v1 = fe_rf32(v + 4); v2 = fe_rf32(v + 8);
    a = v0 * fe_rf32(m + 0x18); b = v1 * fe_rf32(m + 0x1C); c = fe_rf32(m + 0x20) * v2;
    fe_wf32(out + 8, c + (a + b));
}

/* title_pos_calc — 0x800A6244 (main, 448 B).
 * Projects a 3D UI node to screen space:
 *   a0 screen index (record 0x8017A510 + i*0x48), a1 node vec3,
 *   a2 gfx state (camera matrix +0x00, camera pos +0x24), a3 optional vec3
 *   out (camera-space position), stack arg 0 = s16[2] screen x,y out.
 * Clamps to s16 with the ROM's own limits (-32768.0f and the f32 at
 * 0x80123BD4 / 0x80123BD8).
 * Validation: test/fe_diff.c "ui_title_pos_*" and inside "mode_draw_*". */
void fe_title_pos_calc_800A6244(u32 idx, u32 node, u32 gfx, u32 cam_out, u32 xy_out)
{
    u32 sp = fe_frame_push(0x48);
    fe_wf32(sp + 0x3C, fe_rf32(node + 0) - fe_rf32(gfx + 0x24));
    fe_wf32(sp + 0x40, fe_rf32(node + 4) - fe_rf32(gfx + 0x28));
    fe_wf32(sp + 0x44, fe_rf32(node + 8) - fe_rf32(gfx + 0x2C));
    fe_inv3(0x800A61B0u, sp + 0x3C, sp + 0x24, gfx);

    if (fe_rf32(sp + 0x2C) < 2.5f) fe_wf32(sp + 0x2C, 2.5f);
    f32 inv = 1.0f / fe_rf32(sp + 0x2C);
    u32 rec = 0x8017A510u + idx * 0x48u;
    f32 x = fe_rf32(sp + 0x24) * inv * fe_rf32(rec + 0x1C) * fe_rf32(rec + 0x24) + fe_rf32(rec + 0x2C);
    f32 y = fe_rf32(rec + 0x30) - fe_rf32(sp + 0x28) * inv * fe_rf32(rec + 0x20) * fe_rf32(rec + 0x28);

    if (x < -32768.0f)                    fe_w16(xy_out, 0x8000);
    else if (fe_rf32(0x80123BD4u) < x)    fe_w16(xy_out, 0x7FFF);
    else                                  fe_w16(xy_out, (u32)fe_trunc_w_s(x));
    if (y < -32768.0f)                    fe_w16(xy_out + 2, 0x8000);
    else if (fe_rf32(0x80123BD8u) < y)    fe_w16(xy_out + 2, 0x7FFF);
    else                                  fe_w16(xy_out + 2, (u32)fe_trunc_w_s(y));

    if (cam_out) {
        fe_wf32(cam_out + 0, fe_rf32(sp + 0x24));
        fe_wf32(cam_out + 4, fe_rf32(sp + 0x28));
        fe_wf32(cam_out + 8, fe_rf32(sp + 0x2C));
    }
    fe_frame_pop(0x48);
}
