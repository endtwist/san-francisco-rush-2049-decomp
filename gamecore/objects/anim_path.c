/* ============================================================================
 * gamecore/objects/anim_path.c — animated level object updater.
 *
 * Found by emulator write-watchpoints on a moving TRAINORG's runtime record
 * (docs/045 §2): writer PCs 0x800C0638 (prev pos), 0x800C0770 (speed),
 * 0x800C0EE8 (t). Hand decomp (T1) from the race-resident RDRAM image.
 *
 * Everything operates on the gamecore RDRAM mirror through N64 addresses.
 * FPU: single precision, no FMA (-ffp-contract=off), trunc toward zero.
 *
 * Callees that only drive sound / collision bodies / object removal are
 * stubbed LOUDLY (GC_STUB) and counted in g_obj_stubs; the fields they write
 * (obj+0x60/0x64 sfx handle/state) are excluded from validation and listed in
 * STATUS.md.
 * ==========================================================================*/
#include "objects.h"
#include <math.h>

ObjStubCounts g_obj_stubs;
u32 g_obj_reset_calls;

/* ---- mirror field helpers ---------------------------------------------- */
#define RF(a)      gc_rf32(a)
#define WF(a, v)   gc_wf32((a), (v))
#define R32(a)     gc_r32(a)
#define W32(a, v)  gc_w32((a), (v))
#define RS16(a)    gc_rs16(a)
#define R16(a)     gc_r16(a)
#define W16(a, v)  gc_w16((a), (u16)(v))

#define PT(path, i) ((path) + (u32)((s32)(i) * 0x44))

/* ---- stubbed callees ---------------------------------------------------- */
ObjCall g_obj_calls[OBJ_CALLLOG_MAX];
u32 g_obj_ncalls;
static void calllog(u32 addr, u32 a0, u32 a1, u32 a2, u32 a3, const f32* v)
{
    if (g_obj_ncalls < OBJ_CALLLOG_MAX) {
        ObjCall* c = &g_obj_calls[g_obj_ncalls];
        c->addr = addr; c->a[0] = a0; c->a[1] = a1; c->a[2] = a2; c->a[3] = a3;
        for (int i = 0; i < 3; i++) c->v[i] = v ? v[i] : 0.0f;
    }
    g_obj_ncalls++;
}
static void stub_sfx_start(u32 obj)   /* 0x800BF1C8 (s0 = obj) */
{ calllog(0x800BF1C8u, obj, 0, 0, 0, 0); g_obj_stubs.sfx_start++;
  GC_STUB("0x800BF1C8 object loop-sfx start (writes obj+0x60/0x64) not decompiled"); }
static void stub_sfx_update(u32 obj)  /* 0x800BF45C (s0 = obj) */
{ calllog(0x800BF45Cu, obj, 0, 0, 0, 0); g_obj_stubs.sfx_update++;
  GC_STUB("0x800BF45C object loop-sfx update (writes obj+0x60/0x64) not decompiled"); }
static void stub_sfx_stop(u32 obj)    /* 0x800BF394 (s0 = obj) */
{ calllog(0x800BF394u, obj, 0, 0, 0, 0); g_obj_stubs.sfx_stop++;
  GC_STUB("0x800BF394 object sfx stop not decompiled"); }
static void stub_sfx_event(s16 id)    /* 0x800B2D20 */
{ calllog(0x800B2D20u, (u32)(s32)id, 0, 0, 0, 0); g_obj_stubs.sfx_event++;
  GC_STUB("0x800B2D20 path-end sfx event not decompiled"); }
static void stub_sfx_move(s16 id, const f32 d[3])  /* 0x800C0294 */
{ calllog(0x800C0294u, (u32)(s32)id, 0, 0, 0, d); g_obj_stubs.sfx_move++;
  GC_STUB("0x800C0294 positional move sfx not decompiled"); }
static void stub_sfx_orient(s16 id, u32 pos, u32 m24, u32 mat) /* 0x800BF838 */
{ calllog(0x800BF838u, (u32)(s32)id, pos, m24, mat, 0); g_obj_stubs.sfx_orient++;
  GC_STUB("0x800BF838 orientation sfx (writes AnimRec+0x24?) not decompiled"); }
static void stub_body(s8 body, const f32 vel[3], u32 pos, u32 mat) /* 0x800AB750 */
{ calllog(0x800AB750u, (u32)(s32)body, 0, pos, mat, vel); g_obj_stubs.body++;
  GC_STUB("0x800AB750 moving collision body update not decompiled (track/collision workstream)"); }
static void stub_remove(u32 task, u32 obj)
{ (void)obj; calllog(0x8009079Cu, task, 0, 0, 0, 0); g_obj_stubs.remove++;
  GC_STUB("0x80090088/0x800AFA84/0x8009079C object removal not decompiled"); }


/* 0x8008D6B0 mat3 copy (9 floats), 0x4C B. Trivial; validated via reset. */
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
 * Validation: emulator seq r3 covers only the plain branch (GONDOLA1 path
 * ends, frames 538->539, 571->572: forward direction, key scale 1.0). The
 * ping-pong REV choice, key scales != 1 and the PTHD 0xC0 / 0x5000 bits are
 * validated ONLY by the ROM oracle (test_oracle.c: original code in an
 * interpreter vs this C on synthetic inputs; mutants killed).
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

/* tt = time into the segment measured in the travel direction */
static inline f32 seg_tt(u32 ar, u32 p, f32* T)
{
    if (R16(ar + 0x0E) & ANIM_F_REV) { *T = RF(p + 0x38); return *T - RF(ar + 4); }
    *T = RF(p + 0x38);
    return RF(ar + 4);
}

/* ---------------------------------------------------------------------------
 * 0x800C04CC anim_path_position(obj in $a3), 860 B.
 * Distance along the current segment: constant speed (key flags & 0x10000008)
 * d = len * tt/T, else uniformly accelerated d = v0*tt + tt^2*(v1-v0)/(2T).
 * Offset dir*d is quantized to 1/32 ft per axis (trunc toward zero), added to
 * the key position. Writes AnimRec.prev (old pos), obj.pos, AnimRec.speed.
 * Validation: test "move" — obj.pos, AnimRec.prev/speed bit-exact vs RDRAM
 * for every moving object over the 660-frame r3 sequence.
 * -------------------------------------------------------------------------*/
void anim_path_position(u32 obj)
{
    u32 ar = R32(obj + 0x6C);
    s16 seg = RS16(ar + 0x0C);
    u32 ph = R32(ar);
    s16 npts = RS16(ph + 0x14);
    u32 path = R32(ph + 0x1C);
    u32 p = PT(path, seg);
    f32 d, T, tt;

    if (!(seg < npts - 1)) {
        u32 fl = R32(ph + 0x10);
        if (!(fl & PTHD_F_LOOP) && (fl & PTHD_F_PINGPONG2)) return;
    }
    if (R32(p + 0x40) & (PATHPT_F_CONST2 | PATHPT_F_CONST)) {
        tt = seg_tt(ar, p, &T);
        d = RF(p + 0x34) * (tt / T);
    } else {
        s32 nx = seg + 1;
        if (!(nx < npts) && (R32(ph + 0x10) & PTHD_F_LOOP)) nx = 0;
        f32 v0 = RF(p + 0x3C);
        f32 v1 = RF(PT(path, nx) + 0x3C);
        f32 dv = v1 - v0;
        tt = seg_tt(ar, p, &T);
        f32 a = tt * tt;
        a = a * dv;
        f32 den = T * 2.0f;
        a = a / den;
        f32 vt = v0 * tt;
        d = vt + a;
    }
    f32 v[3] = { RF(p + 0x0C), RF(p + 0x10), RF(p + 0x14) };
    WF(ar + 0x18, RF(obj + 0x38));
    WF(ar + 0x1C, RF(obj + 0x3C));
    WF(ar + 0x20, RF(obj + 0x40));
    v[0] = v[0] * d; v[1] = v[1] * d; v[2] = v[2] * d;
    for (int i = 0; i < 3; i++) {
        f32 s = v[i] * 32.0f;
        s32 q = (s32)s;                      /* trunc.w.s */
        v[i] = (f32)q * 0.03125f;            /* 0x3D000000 */
    }
    WF(obj + 0x38, v[0] + RF(p + 0));
    WF(obj + 0x3C, v[1] + RF(p + 4));
    WF(obj + 0x40, v[2] + RF(p + 8));
    v[0] = RF(obj + 0x38) - RF(ar + 0x18);
    v[1] = RF(obj + 0x3C) - RF(ar + 0x1C);
    v[2] = RF(obj + 0x40) - RF(ar + 0x20);
    {
        f32 s2 = v[0] * v[0] + v[1] * v[1];
        f32 z2 = v[2] * v[2];
        f32 m = z2 + s2;
        m = sqrtf(m);
        WF(ar + 0x10, m / RF(OBJ_G_DT));
    }
    if (R32(ph + 0x10) & PTHD_F_SFX) {
        int on = 1;
        if (R32(OBJ_G_GAMEMODE) == 5) {
            f32 dx = RF(obj + 0x38) - RF(OBJ_G_PLAYERPOS + 0x08);
            f32 dy = RF(obj + 0x3C) - RF(OBJ_G_PLAYERPOS + 0x0C);
            f32 dz = RF(obj + 0x40) - RF(OBJ_G_PLAYERPOS + 0x10);
            f32 s2 = dx * dx + dy * dy;
            f32 m = dz * dz + s2;
            if (RF(OBJ_G_SFXDIST2_B) < m) on = 0;
        }
        if (on) stub_sfx_move(RS16(ph + 0x16), v);
    }
}

/* ---------------------------------------------------------------------------
 * 0x800C00E0 anim_path_orient(obj in $s1), 436 B.
 * Key flag 0x20 or zero-length segment: matrix from this key's quaternion.
 * Otherwise slerp(tt/T, key.quat, next.quat) -> matrix (next wraps to 0 only
 * when the path loops). Writes obj+0x14 (3x3).
 * Validation: test "orient" — obj matrix bit-exact vs RDRAM, r3 sequence.
 * -------------------------------------------------------------------------*/
void anim_path_orient(u32 obj)
{
    u32 ar = R32(obj + 0x6C);
    s16 seg = RS16(ar + 0x0C);
    u32 ph = R32(ar);
    u32 path = R32(ph + 0x1C);
    u32 p = PT(path, seg);
    f32 q0[4], q1[4], q[4], m[9];
    int i;

    for (i = 0; i < 4; i++) q0[i] = RF(p + 0x24 + 4 * i);
    if (R32(p + 0x40) & PATHPT_F_FIXROT) {
        rom_quat_to_mat3(m, q0, 1);
    } else {
        f32 T, tt = seg_tt(ar, p, &T);
        if (T == 0.0f) {
            rom_quat_to_mat3(m, q0, 1);
        } else {
            s32 nx = seg + 1;
            if (!(nx < RS16(ph + 0x14)) && (R32(ph + 0x10) & PTHD_F_LOOP)) nx = 0;
            for (i = 0; i < 4; i++) q1[i] = RF(PT(path, nx) + 0x24 + 4 * i);
            rom_quat_slerp(tt / T, q0, q1, q);
            rom_quat_to_mat3(m, q, 1);
        }
    }
    for (i = 0; i < 9; i++) WF(obj + 0x14 + 4 * i, m[i]);

    if (R32(ph + 0x10) & PTHD_F_SFX) {
        int on = 1;
        if (R32(OBJ_G_GAMEMODE) == 5) {
            f32 dx = RF(obj + 0x38) - RF(OBJ_G_PLAYERPOS + 0x08);
            f32 dy = RF(obj + 0x3C) - RF(OBJ_G_PLAYERPOS + 0x0C);
            f32 dz = RF(obj + 0x40) - RF(OBJ_G_PLAYERPOS + 0x10);
            f32 s2 = dx * dx + dy * dy;
            f32 mm = dz * dz + s2;
            if (RF(OBJ_G_SFXDIST2_A) < mm) on = 0;
        }
        if (on) stub_sfx_orient(RS16(ph + 0x16), obj + 0x38, ar + 0x24, obj + 0x14);
    }
}

/* display-slot write used by the trigger and texture-anim paths */
static void disp_write(u32 ph, u32 obj, u16 v)
{
    if (!(R32(ph + 0x10) & PTHD_F_NOTEXANIM))
        W16(OBJ_G_DISP_TBL + (u32)(RS16(obj + 0x0E) * 0x44), v);
}

/* ---------------------------------------------------------------------------
 * trigger state machine (0x800C0B60..0x800C0EB4) for PTHD flag 0x40 paths
 * (trap doors, glass wall, toilet; driven by TRIGGER records). Returns 1 if
 * the updater must return immediately (0x800C0CAC path).
 * Validation: no emulator recording fires a trigger. ROM oracle only: the
 * fuzz cases (random PTHD/link flags, valid link records) match the original
 * code bit-exact incl. stub call order, and mutants in this section are
 * killed. Not yet shown on a state the game actually produces.
 * -------------------------------------------------------------------------*/
static int trigger_section(u32 obj, u32 ar, u32 ph)
{
    u32 a0 = R32(ph + 0x10);
    if (a0 & 0x4000) {
        if (!(a0 & 0x200)) {
            if (a0 & 0x400) return 0;
            u16 v1 = R16(ar + 0x0E);
            if (v1 & 4) {
                u16 f = (u16)(v1 & 0xFFFB);
                W16(ar + 0x0E, f);
                W16(ar + 0x0E, f | 8);
                u32 p = PT(R32(ph + 0x1C), RS16(ar + 0x0C));
                WF(ar + 4, RF(p + 0x38) - RF(ar + 4));
                a0 = R32(ph + 0x10);
            }
            if (a0 & 0x100) { stub_sfx_stop(obj); a0 = R32(ph + 0x10); }
            W32(ph + 0x10, a0 & ~0x100u);
            return 0;
        }
        if (a0 & 0x400) {
            W32(ph + 0x10, a0 & ~0x500u);
            stub_sfx_stop(obj);
            a0 = R32(ph + 0x10);
        }
        W32(ph + 0x10, a0 & ~0x200u);
        return 0;
    }
    if ((a0 & 0x2000) && (a0 & 0x100000)) {
        u32 lk = R32(ph + 0x18);
        if (R32(lk + 0x10) & 0x100) {
            u32 f = a0 & ~0x100000u;
            W32(ph + 0x10, f);
            f |= 0x200400u;
            W32(ph + 0x10, f);
            if (!(f & 0x8000)) W16(OBJ_G_DISP_TBL + (u32)(RS16(obj + 0x0E) * 0x44), R16(0x80142A7Au));
            stub_sfx_start(obj);
            return 1;
        }
    }
    if (!(a0 & 0x400) || !(a0 & 0x200)) return 0;
    {
        u32 lk = R32(ph + 0x18);
        u32 v0 = R32(lk + 0x10);
        if (v0 & 0x100) {
            W32(lk + 0x10, v0 & ~0x100u);
            a0 = R32(ph + 0x10);
        } else if (a0 & 0x1000) {
            u32 lar = R32(lk + 0x20);
            u16 a1 = R16(lar + 0x0E);
            if (a1 & 8) { u16 f = (u16)(a1 & 0xFFF7); W16(lar + 0x0E, f); W16(lar + 0x0E, f | 4); }
            else        { u16 f = (u16)(a1 & 0xFFFB); W16(lar + 0x0E, f); W16(lar + 0x0E, f | 8); }
            u32 p = PT(R32(lk + 0x1C), RS16(lar + 0x0C));
            WF(lar + 4, RF(p + 0x38) - RF(lar + 4));
            a0 = R32(ph + 0x10);
        }
    }
    a0 &= ~0x700u;
    W32(ph + 0x10, a0);
    if (a0 & 0x1000) {
        if (a0 & 0x200000) {
            u32 f = a0 & ~0x200000u; W32(ph + 0x10, f);
            f |= 0x100000u;          W32(ph + 0x10, f);
            if (!(f & 0x8000)) W16(OBJ_G_DISP_TBL + (u32)(RS16(obj + 0x0E) * 0x44), R16(0x80142A78u));
            stub_sfx_stop(obj);
        } else {
            u32 f = a0 & ~0x100000u; W32(ph + 0x10, f);
            f |= 0x200000u;          W32(ph + 0x10, f);
            if (!(f & 0x8000)) W16(OBJ_G_DISP_TBL + (u32)(RS16(obj + 0x0E) * 0x44), R16(0x80142A7Au));
            stub_sfx_start(obj);
        }
        return 0;
    }
    if (a0 & 0x200000) {
        u32 f = a0 & ~0x200000u; W32(ph + 0x10, f);
        f |= 0x100000u;          W32(ph + 0x10, f);
        if (!(f & 0x8000)) W16(OBJ_G_DISP_TBL + (u32)(RS16(obj + 0x0E) * 0x44), R16(0x80142A78u));
        stub_sfx_stop(obj);
    }
    return 0;
}

/* ---------------------------------------------------------------------------
 * 0x800C0AC0 anim_object_update(task in $a0, mode in $a1), 2876 B.
 * Per-object process: run gate, trigger state machine (flag 0x40), advance
 * AnimRec.t by dt and step segments (forward / reverse / ping-pong / loop /
 * stop), move (0x800C04CC), orient (0x800C00E0), model texture-frame anim
 * (table 0x80117530 + 0x801427C0 -> display slot 0x8012E714), moving
 * collision body (stub), per-row scale interpolation.
 * Validation: emulator seq r3 (660 frames, single-step + free-run) for the
 * paths Track 1 reaches. Paths it never reaches (scale interpolation, model
 * id 0x169 timer, reverse-at-seg-0 STOPSTART/PINGPONG2, trigger section,
 * sfx decisions) are validated only against the ROM code via the oracle
 * (test_oracle.c), with mutation checks (tools/objects/mutants.sh).
 * -------------------------------------------------------------------------*/
void anim_object_update(u32 task, s32 mode)
{
    if ((s16)mode == 0) { stub_remove(task, 0); return; }   /* 0x8009079C(task,1) */
    {
        u32 g = R32(OBJ_G_GATE_A);
        if (!(g & 0x7C0000u) && !(g & 8)) return;
        if (R32(OBJ_G_GATE_B) != 0) return;
    }
    u32 obj = R32(task + 0x0C);
    u32 ar = R32(obj + 0x6C);
    u32 ph = R32(ar);
    int moved = 0;

    if (R32(ph + 0x10) & PTHD_F_TRIGGERED) {
        if (trigger_section(obj, ar, ph)) return;
    }
    if (R32(ph + 0x10) & PTHD_F_STOPPED) return;

    /* ---- advance time / segments (0x800C0EC4..0x800C1120) ---- */
    WF(ar + 4, RF(ar + 4) + RF(OBJ_G_DT));
    s16 seg = RS16(ar + 0x0C);
    u32 p = PT(R32(ph + 0x1C), seg);
    for (;;) {
        f32 t = RF(ar + 4);
        f32 T = RF(p + 0x38);
        if (!(T <= t)) break;
        u16 fl = R16(ar + 0x0E);
        int done = 0;
        WF(ar + 4, t - T);
        if (fl & ANIM_F_REV) {
            if (seg != 0) {
                W16(ar + 0x0C, seg - 1);
            } else {
                u32 a0;
                if (R32(ph + 0x10) & PTHD_F_STOPSTART) {
                    done = 1;
                    anim_path_reset(0, obj);
                    stub_sfx_start(obj);
                    a0 = R32(ph + 0x10);
                } else {
                    u16 f = (u16)(fl & 0xFFF7);
                    W16(ar + 0x0E, f);
                    W16(ar + 0x0E, f | ANIM_F_FWD);
                    a0 = R32(ph + 0x10);
                    if (a0 & PTHD_F_PINGPONG2) {
                        W32(ph + 0x10, a0 | PTHD_F_STOPPED);
                        done = 1;
                        WF(ar + 4, 0.0f);
                        a0 = R32(ph + 0x10);
                    }
                }
                if (a0 & PTHD_F_SFX) stub_sfx_event(RS16(ph + 0x16));
            }
        } else {
            s16 npts = RS16(ph + 0x14);
            if (npts == seg + 1) {
                if (R32(ph + 0x10) & PTHD_F_PINGPONG2) {
                    u16 f = (u16)(fl & 0xFFFB);
                    W16(ar + 0x0E, f);
                    W16(ar + 0x0E, f | ANIM_F_REV);
                    W16(ar + 0x0C, seg - 1);
                } else {
                    W16(ar + 0x0C, 0);
                    if (R32(ph + 0x10) & PTHD_F_SFX) stub_sfx_event(RS16(ph + 0x16));
                }
            } else {
                W16(ar + 0x0C, seg + 1);
                s16 s1 = RS16(ar + 0x0C);
                u32 pn = PT(R32(ph + 0x1C), s1);
                if (R32(pn + 0x40) & PATHPT_F_STOP) {
                    W32(ph + 0x10, R32(ph + 0x10) | PTHD_F_STOPPED);
                    done = 1;
                    WF(ar + 4, 0.0f);
                } else if (RS16(ph + 0x14) == s1 + 1) {
                    u32 a0 = R32(ph + 0x10);
                    if (a0 & PTHD_F_PINGPONG) {
                        u16 f = (u16)(R16(ar + 0x0E) & 0xFFFB);
                        W16(ar + 0x0E, f);
                        W16(ar + 0x0E, f | ANIM_F_REV);
                        W16(ar + 0x0C, s1 - 1);
                    } else if (a0 & PTHD_F_STOPSTART) {
                        u16 f = (u16)(R16(ar + 0x0E) & 0xFFFB);
                        W16(ar + 0x0E, f);
                        W16(ar + 0x0E, f | ANIM_F_REV);
                        W16(ar + 0x0C, s1 - 1);
                        WF(ar + 4, 0.0f);
                        W32(ph + 0x10, R32(ph + 0x10) | PTHD_F_STOPPED);
                    } else if (!(a0 & PTHD_F_LOOP)) {
                        anim_path_reset(0, obj);
                        if (R32(ph + 0x10) & PTHD_F_SFX) stub_sfx_event(RS16(ph + 0x16));
                    }
                }
            }
        }
        seg = RS16(ar + 0x0C);
        p = PT(R32(ph + 0x1C), seg);
        if (done) break;
    }

    /* ---- move + orient (0x800C1124..0x800C11C4) ---- */
    {
        u32 kf = R32(p + 0x40);
        if (!(kf & PATHPT_F_HOLDPOS)) {
            anim_path_position(obj);
            moved = 1;
            kf = R32(PT(R32(ph + 0x1C), RS16(ar + 0x0C)) + 0x40);
        }
        if (!(kf & PATHPT_F_NOSCALE) || !(kf & PATHPT_F_NOROT_A)) {
            moved = 1;
            anim_path_orient(obj);
        }
        if (moved) {
            if (R32(ph + 0x10) & PTHD_F_STOPPED) stub_sfx_start(obj);
            else stub_sfx_update(obj);
        } else {
            stub_sfx_start(obj);
        }
    }

    /* ---- model texture-frame animation (0x800C11C8..0x800C12DC) ---- */
    u32 mrec = OBJ_G_MODEL_TBL + (u32)(RS16(obj + 0x10) * 0x30);
    if (RS16(mrec + 0x14) != -1) {
        f32 tm = RF(task + 0x10) - RF(OBJ_G_DT);
        WF(task + 0x10, tm);
        if (!(tm <= 0.0f)) return;
        s16 id = RS16(mrec + 0x14);
        if (id == 0x169) WF(task + 0x10, 0.25f);           /* 0x3E800000 */
        else if (id == 0x16D) WF(task + 0x10, RF(OBJ_G_TEXTIMER_B));
        s16 fr = (s16)(RS16(task + 4) + 1);
        W16(task + 4, fr);
        if (!(fr < RS16(obj + 0x5A))) { W16(task + 4, 0); fr = 0; }
        s16 a1 = (s16)(RS16(obj + 0x58) + fr);
        if (a1 != RS16(obj + 0x50)) {
            u16 tex = R16(OBJ_G_TEXFRAMES + (u32)(a1 * 2));
            disp_write(ph, obj, tex);
            W16(obj + 0x50, a1);
        }
    }

    /* ---- moving collision body (0x800C12E0..0x800C1418) ---- */
    if (RS16(mrec + 0x10) == 4) {
        u32 pp = PT(R32(ph + 0x1C), RS16(ar + 0x0C));
        f32 vel[3];
        if (R16(ar + 0x0E) & ANIM_F_REV) {
            for (int i = 0; i < 3; i++) { f32 ns = -RF(ar + 0x10); vel[i] = RF(pp + 0x0C + 4 * i) * ns; }
        } else {
            for (int i = 0; i < 3; i++) vel[i] = RF(pp + 0x0C + 4 * i) * RF(ar + 0x10);
        }
        stub_body(gc_rs8(obj + 0x65), vel, obj + 0x38, obj + 0x14);
    }

    /* ---- scale interpolation (0x800C141C..0x800C1574) ---- */
    {
        s16 sg = RS16(ar + 0x0C);
        u32 path = R32(ph + 0x1C);
        u32 pp = PT(path, sg);
        if (!(R32(pp + 0x40) & PATHPT_F_NOSCALE)) {
            s32 nx = sg + 1;
            if (!(nx < RS16(ph + 0x14))) nx = 0;
            f32 T, tt = seg_tt(ar, pp, &T);
            f32 fr = tt / T;
            f32 s[3];
            for (int i = 0; i < 3; i++) {
                f32 a = RF(pp + 0x18 + 4 * i);
                f32 b = RF(PT(path, nx) + 0x18 + 4 * i);
                f32 d = b - a;
                d = d * fr;
                s[i] = d + a;
            }
            for (int r = 0; r < 3; r++)
                for (int c = 0; c < 3; c++) {
                    u32 a = obj + 0x14 + (u32)(r * 12 + c * 4);
                    WF(a, RF(a) * s[r]);
                }
        }
    }

    /* ---- liveness (0x800C1578..0x800C15C0) ---- */
    if (!(gc_r8(obj + 4) & 2)) stub_remove(task, obj);
}
