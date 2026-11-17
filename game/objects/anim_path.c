/*
 * anim_path — resets an animated path object to one of its keys.
 *
 * anim_path_reset(seg, obj) teleports the object to key seg of its path
 * (gondola and cable-car return to start). The animation record gets the
 * direction (reverse when the path is ping-pong and seg is the last key,
 * otherwise forward), the key index, and zero time and speed. The key position
 * is copied to the object and to the record's previous position, the path
 * header's stop and arm flag bits are set, and the object matrix is built from
 * the key quaternion. The record keeps a transposed copy of that matrix and the
 * object matrix rows are then scaled by the key scale. Also holds
 * the call counter g_obj_reset_calls and the stub call log g_obj_calls used by
 * the tests. rom_mat3_copy and rom_mat3_transpose are C versions of two small
 * ROM helpers.
 *
 * ROM: 0x800C085C (612 bytes)  anim_path_reset
 * ROM: 0x8008D6B0 (76 bytes)  rom_mat3_copy
 * ROM: 0x800C0828 (52 bytes)  rom_mat3_transpose
 */
#include "objects.h"
#include <math.h>

u32 g_obj_reset_calls;
ObjCall g_obj_calls[OBJ_CALLLOG_MAX];
u32 g_obj_ncalls;

/* ---- mirror field helpers ---------------------------------------------- */
#define RF(a)      gc_rf32(a)
#define WF(a, v)   gc_wf32((a), (v))
#define R32(a)     gc_r32(a)
#define W32(a, v)  gc_w32((a), (v))
#define RS16(a)    gc_rs16(a)
#define W16(a, v)  gc_w16((a), (u16)(v))

#define PT(path, i) ((path) + (u32)((s32)(i) * 0x44))

/* 0x8008D6B0 mat3 copy (9 floats), 0x4C B. */
static void rom_mat3_copy(u32 src, u32 dst)
{ for (int i = 0; i < 9; i++) WF(dst + 4 * i, RF(src + 4 * i)); }

/* 0x800C0828 in-place 3x3 transpose, 0x34 B. Validated via reset. */
static void rom_mat3_transpose(u32 m)
{
    f32 a1 = RF(m + 4), a3 = RF(m + 0xC), a6 = RF(m + 0x18), a2 = RF(m + 8);
    f32 a7 = RF(m + 0x1C), a5 = RF(m + 0x14);
    WF(m + 0xC, a1); WF(m + 4, a3); WF(m + 0x18, a2); WF(m + 8, a6);
    WF(m + 0x14, a7); WF(m + 0x1C, a5);
}

/* ---------------------------------------------------------------------------
 * 0x800C085C anim_path_reset(seg in $a0, obj in $s3), 612 B.
 * Teleports the object to key `seg` (gondola / cable-car return to start):
 * direction (reverse if ping-pong and at last key), seg, t = speed = 0,
 * obj.pos = AnimRec.prev = key pos, PTHD stop/arm bits, matrix from the key
 * quaternion, AnimRec+0x24 = transpose of that rotation, rows scaled by the
 * key scale.
 * -------------------------------------------------------------------------*/
void anim_path_reset(s32 seg, u32 obj)
{
    u32 ar = R32(obj + 0x6C);
    u32 ph = R32(ar);
    if ((R32(ph + 0x10) & PTHD_F_PINGPONG) && !(seg < RS16(ph + 0x14) - 1))
        W16(ar + 0x0E, ANIM_F_REV);
    else
        W16(ar + 0x0E, ANIM_F_FWD);
    W16(ar + 0x0C, seg);
    seg = RS16(ar + 0x0C);
    WF(ar + 4, 0.0f);
    WF(ar + 0x10, 0.0f);
    u32 p = PT(R32(ph + 0x1C), seg);
    WF(obj + 0x38, RF(p + 0)); WF(obj + 0x3C, RF(p + 4)); WF(obj + 0x40, RF(p + 8));
    WF(ar + 0x18, RF(p + 0));  WF(ar + 0x1C, RF(p + 4));  WF(ar + 0x20, RF(p + 8));
    u32 v0 = R32(ph + 0x10);
    if (v0 & 0xC0) { v0 |= PTHD_F_STOPPED; W32(ph + 0x10, v0); W32(ph + 0x20, ar); }
    if (v0 & 0x5000) W32(ph + 0x10, v0 | 0x400);
    {
        f32 q[4], m[9];
        for (int i = 0; i < 4; i++) q[i] = RF(p + 0x24 + 4 * i);
        rom_quat_to_mat3(m, q, 1);
        for (int i = 0; i < 9; i++) WF(obj + 0x14 + 4 * i, m[i]);
    }
    rom_mat3_copy(obj + 0x14, ar + 0x24);
    rom_mat3_transpose(ar + 0x24);
    for (int r = 0; r < 3; r++) {
        f32 sc = RF(p + 0x18 + 4 * r);
        for (int c = 0; c < 3; c++) {
            u32 a = obj + 0x14 + (u32)(r * 12 + c * 4);
            WF(a, RF(a) * sc);
        }
    }
    g_obj_reset_calls++;   /* call counter (decompiled function, not a stub) */
}
