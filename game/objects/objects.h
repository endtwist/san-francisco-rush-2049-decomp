/* ============================================================================
 * gamecore/objects/objects.h — animated level objects (elevators, trains,
 * gondolas, trolleys, flags, trap doors) driven by PTHD/PATH animation data.
 *
 * Findings + validation: docs/045-animated-objects-water.md.
 *
 * All functions here operate on the core RDRAM mirror (gamecore/core) with
 * N64 addresses, exactly like the ROM code: an object is identified by its
 * KSEG0 address and every field read/write goes through the gc_r / gc_w accessors. That
 * keeps the byte layout ROM-exact (A.2 rule 4) and lets the validation
 * harness compare the mirror against RDRAM dumps word-for-word.
 *
 * The structs below are LAYOUT DOCUMENTATION (N64 big-endian layout, MIPS
 * pointers stored as u32 N64 addresses) with offsetof asserts. They are not
 * overlaid on the mirror (the mirror is big-endian; the host is not).
 * ==========================================================================*/
#ifndef GAMECORE_OBJECTS_H
#define GAMECORE_OBJECTS_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- PTHD record (0x24 bytes): one per animated object path -------------
 * Track 1: 28 records @ 0x803456D0 (count at the PTHD section header
 * 0x80345B18 = 0x1C). Validated: records decode to TRAPDOOR2 .. TRIGGER with
 * path pointers that tile PATH @ 0x80344190 exactly (npts * 0x44 each). */
typedef struct PthdRec {
    char name[16];  /* 0x00 "ELEVATOR1" etc.                                */
    u32  flags;     /* 0x10 behaviour bits (below); also RUNTIME state bits */
    s16  npts;      /* 0x14 number of PathPt                                */
    s16  sfx;       /* 0x16 sound id passed to the sfx helpers (stubbed)    */
    u32  link;      /* 0x18 IMAG ptr, or for TRIGGER: linked PthdRec*       */
    u32  path;      /* 0x1C PathPt* (into PATH section)                     */
    u32  anim;      /* 0x20 AnimRec* (runtime) or object id / -1            */
} PthdRec;
GC_ASSERT_OFFSET(PthdRec, flags, 0x10);
GC_ASSERT_OFFSET(PthdRec, npts,  0x14);
GC_ASSERT_OFFSET(PthdRec, sfx,   0x16);
GC_ASSERT_OFFSET(PthdRec, link,  0x18);
GC_ASSERT_OFFSET(PthdRec, path,  0x1C);
GC_ASSERT_OFFSET(PthdRec, anim,  0x20);
GC_ASSERT_SIZE(PthdRec, 0x24);

/* PTHD flag bits as used by 0x800C0AC0 / 0x800C04CC / 0x800C00E0. */
#define PTHD_F_PINGPONG   0x00000001u  /* reverse at the last point          */
#define PTHD_F_LOOP       0x00000002u  /* wrap last point -> point 0         */
#define PTHD_F_SFX        0x00000020u  /* positional sfx while moving        */
#define PTHD_F_TRIGGERED  0x00000040u  /* trigger state machine (doors etc.) */
#define PTHD_F_PINGPONG2  0x00000080u  /* reverse / stop-at-end variant      */
#define PTHD_F_STOPPED    0x00000100u  /* runtime: path finished, not moving */
#define PTHD_F_NOTEXANIM  0x00008000u  /* suppress 0x8012E714 display writes */
#define PTHD_F_STOPSTART  0x00004000u

/* ---- PathPt (0x44 bytes): one key of an object path ---------------------- */
typedef struct PathPt {
    f32 pos[3];     /* 0x00 world position (ft)                            */
    f32 dir[3];     /* 0x0C unit vector to the next key                    */
    f32 scale[3];   /* 0x18 per-axis scale (rows of the object matrix)     */
    f32 quat[4];    /* 0x24 orientation quaternion (x, y, z, w)            */
    f32 len;        /* 0x34 segment length (ft)                            */
    f32 time;       /* 0x38 segment duration (s) == len / speed, or dwell  */
    f32 speed;      /* 0x3C speed at this key (ft/s)                       */
    u32 flags;      /* 0x40 key flags (below)                              */
} PathPt;
GC_ASSERT_OFFSET(PathPt, dir,   0x0C);
GC_ASSERT_OFFSET(PathPt, scale, 0x18);
GC_ASSERT_OFFSET(PathPt, quat,  0x24);
GC_ASSERT_OFFSET(PathPt, len,   0x34);
GC_ASSERT_OFFSET(PathPt, time,  0x38);
GC_ASSERT_OFFSET(PathPt, speed, 0x3C);
GC_ASSERT_OFFSET(PathPt, flags, 0x40);
GC_ASSERT_SIZE(PathPt, 0x44);

#define PATHPT_F_HOLDPOS   0x00000002u  /* do not move position this key     */
#define PATHPT_F_NOROT_A   0x00000004u  /* (with 0x10) skip orientation      */
#define PATHPT_F_CONST     0x00000008u  /* constant speed (else accelerate)  */
#define PATHPT_F_NOSCALE   0x00000010u  /* skip scale; (with 4) skip rotate  */
#define PATHPT_F_FIXROT    0x00000020u  /* use this key's quat, no slerp     */
#define PATHPT_F_STOP      0x00000040u  /* stop when this key is reached     */
#define PATHPT_F_CONST2    0x10000000u  /* constant speed (dwell keys)       */

/* ---- AnimRec (0x48 bytes): runtime path state, heap-allocated ------------
 * Track 1: 21 records in the heap chunk @ 0x80383DE0 (FEDCBA98 header). */
typedef struct AnimRec {
    u32 pthd;       /* 0x00 PthdRec*                                      */
    f32 t;          /* 0x04 time into the current segment (s)             */
    u32 unk08;      /* 0x08 (0x7FFF0BAD heap fill in every dump)          */
    s16 seg;        /* 0x0C current segment / key index                   */
    u16 flags;      /* 0x0E 4 = forward, 8 = reversed                     */
    f32 speed;      /* 0x10 measured speed |pos - prev| / dt (ft/s)       */
    f32 nominal;    /* 0x14 nominal speed (not touched by the updater)    */
    f32 prev[3];    /* 0x18 position before this frame's move             */
    f32 m24[9];     /* 0x24 3x3 used by the sfx helper 0x800BF838         */
} AnimRec;
GC_ASSERT_OFFSET(AnimRec, t,     0x04);
GC_ASSERT_OFFSET(AnimRec, seg,   0x0C);
GC_ASSERT_OFFSET(AnimRec, flags, 0x0E);
GC_ASSERT_OFFSET(AnimRec, speed, 0x10);
GC_ASSERT_OFFSET(AnimRec, prev,  0x18);
GC_ASSERT_OFFSET(AnimRec, m24,   0x24);
GC_ASSERT_SIZE(AnimRec, 0x48);

#define ANIM_F_FWD 0x0004u
#define ANIM_F_REV 0x0008u

/* ---- DynObj (0x70 bytes): dynamic world object ---------------------------
 * Track 1: 21 objects @ 0x8014DFA0 (pool record list @ 0x80143FC8). Only the
 * fields the path updater touches are named. */
typedef struct DynObj {
    u32 prev;       /* 0x00 list link                                     */
    u8  flags4;     /* 0x04 bit 2 = keep alive (else removed, see C.7)    */
    u8  pad05[3];
    u32 id;         /* 0x08 object id (PTHD+0x20 refers to it) or -1      */
    u16 unk0c;      /* 0x0C                                               */
    s16 disp;       /* 0x0E display slot: 0x8012E714 + disp*0x44          */
    s16 model;      /* 0x10 model index: table 0x80117530 + model*0x30    */
    u16 pad12;
    f32 mat[9];     /* 0x14 3x3 orientation*scale (row-major)             */
    f32 pos[3];     /* 0x38 world position (ft)                           */
    u8  pad44[0x0C];
    s16 texframe;   /* 0x50 current texture-anim frame index              */
    u8  pad52[6];
    s16 tex0;       /* 0x58 first texture-anim frame                      */
    s16 ntex;       /* 0x5A texture-anim frame count                      */
    u8  pad5c[4];
    u32 sfx;        /* 0x60 sfx handle (sound helpers, stubbed)           */
    s8  sfxstate;   /* 0x64 sfx state                                     */
    s8  body;       /* 0x65 collision body index (0x800AB750, stubbed)    */
    u8  pad66[6];
    u32 anim;       /* 0x6C AnimRec*                                      */
} DynObj;
GC_ASSERT_OFFSET(DynObj, id,       0x08);
GC_ASSERT_OFFSET(DynObj, disp,     0x0E);
GC_ASSERT_OFFSET(DynObj, model,    0x10);
GC_ASSERT_OFFSET(DynObj, mat,      0x14);
GC_ASSERT_OFFSET(DynObj, pos,      0x38);
GC_ASSERT_OFFSET(DynObj, texframe, 0x50);
GC_ASSERT_OFFSET(DynObj, tex0,     0x58);
GC_ASSERT_OFFSET(DynObj, ntex,     0x5A);
GC_ASSERT_OFFSET(DynObj, sfx,      0x60);
GC_ASSERT_OFFSET(DynObj, sfxstate, 0x64);
GC_ASSERT_OFFSET(DynObj, body,     0x65);
GC_ASSERT_OFFSET(DynObj, anim,     0x6C);
GC_ASSERT_SIZE(DynObj, 0x70);

/* ---- Task (0x18 bytes): process record that calls the updater ------------
 * Track 1: @ 0x80138880.. (stride 0x18), fn = 0x800C0AC0. */
typedef struct ObjTask {
    u32 prev;       /* 0x00 */
    s16 frame;      /* 0x04 texture-anim frame counter                    */
    s16 unk06;
    u32 unk08;
    u32 obj;        /* 0x0C DynObj*                                       */
    f32 timer;      /* 0x10 texture-anim countdown (s)                    */
    u32 fn;         /* 0x14 0x800C0AC0                                    */
} ObjTask;
GC_ASSERT_OFFSET(ObjTask, frame, 0x04);
GC_ASSERT_OFFSET(ObjTask, obj,   0x0C);
GC_ASSERT_OFFSET(ObjTask, timer, 0x10);
GC_ASSERT_SIZE(ObjTask, 0x18);

/* ---- ROM globals read by the updater (addresses, validated in dumps) ---- */
#define OBJ_G_DT          0x8002EB94u  /* f32 frame dt = 1/30 (0x3D088889)  */
#define OBJ_G_GATE_A      0x801174B4u  /* u32 run gate (& 0x7C0000 | & 8)   */
#define OBJ_G_GATE_B      0x801170FCu  /* u32 pause: nonzero -> skip        */
#define OBJ_G_MODEL_TBL   0x80117530u  /* 0x30-byte model records           */
#define OBJ_G_DISP_TBL    0x8012E714u  /* 0x44-byte display slots           */
#define OBJ_G_TEXFRAMES   0x801427C0u  /* u16 texture id per anim frame     */
#define OBJ_G_GAMEMODE    0x8014A110u  /* u32 (==5 enables sfx distance)    */
#define OBJ_G_PLAYERPOS   0x80152818u  /* player car state; pos at +8      */
#define OBJ_G_SFXDIST2_A  0x80123E84u  /* 22500 = 150^2  (orient sfx)       */
#define OBJ_G_SFXDIST2_B  0x80123E88u  /* 202500 = 450^2 (move sfx)         */
#define OBJ_G_TEXTIMER_B  0x80123E8Cu  /* 0.0425 s (model tbl id 0x16D)     */

/* ---- math (objmath.c) ---------------------------------------------------- */
f32  rom_sinf(f32 x);                                   /* 0x80008730 */
f32  rom_asin_acos(f32 x, s32 acos_mode);               /* 0x8009C3F8 */
void rom_quat_to_mat3(f32 m[9], const f32 q[4], s32 unit); /* 0x800BFBE8 */
void rom_quat_slerp(f32 t, const f32 q0[4], const f32 q1[4], f32 out[4]); /* 0x800BFD8C */

/* ---- path animation (anim_path.c) ---------------------------------------- */
void anim_path_position(u32 obj);          /* 0x800C04CC */
void anim_path_orient(u32 obj);            /* 0x800C00E0 */
void anim_object_update(u32 task, s32 mode); /* 0x800C0AC0 */
/* 0x800C085C: ROM takes seg in $a0 and the DynObj in $s3 (non-ABI). */
void anim_path_reset(s32 seg, u32 obj);
extern u32 g_obj_reset_calls;   /* anim_path_reset calls (NOT a stub) */

/* ---- texture animation (texanim.c) --------------------------------------- */
void tex_dl_set_image(u32 dl, u32 img);                         /* 0x800BD080 */
void tex_dl_scroll(u32 dl, s32 uls, s32 ult, s32 lrs, s32 lrt); /* 0x800BD104 */
void tex_anim_update(u32 ticks);                                /* 0x800BD2C8 */
#define OBJ_G_TICKS 0x8002EB98u  /* u32: 2 at tex_anim_update call time  */

/* Per-call log of stubbed side-effect calls (for tests/integration). */
typedef struct ObjStubCounts {
    u32 sfx_start;   /* 0x800BF1C8 (obj+0x60/0x64 sound helpers)  */
    u32 sfx_update;  /* 0x800BF45C                                */
    u32 sfx_stop;    /* 0x800BF394                                */
    u32 sfx_event;   /* 0x800B2D20                                */
    u32 sfx_move;    /* 0x800C0294                                */
    u32 sfx_orient;  /* 0x800BF838                                */
    u32 body;        /* 0x800AB750 collision body update          */
    u32 remove;      /* 0x80090088 / 0x800AFA84 / 0x8009079C       */
} ObjStubCounts;
extern ObjStubCounts g_obj_stubs;

/* Ordered log of stubbed calls with their arguments, as the ROM would pass
 * them (used by the ROM-oracle test to compare call sequence + args):
 *   sfx start/update/stop 0x800BF1C8/0x800BF45C/0x800BF394: a[0] = obj ($s0)
 *   sfx event 0x800B2D20: a[0] = id;  move sfx 0x800C0294: a[0] = id, v = d
 *   orient sfx 0x800BF838: a[0..3] = id, &pos, &AnimRec+0x24, &mat
 *   body 0x800AB750: a[0] = body, v = vel, a[2] = &pos, a[3] = &mat
 *   removal (logged as its last call 0x8009079C): a[0] = task          */
typedef struct ObjCall { u32 addr; u32 a[4]; f32 v[3]; } ObjCall;
#define OBJ_CALLLOG_MAX 32
extern ObjCall g_obj_calls[OBJ_CALLLOG_MAX];
extern u32 g_obj_ncalls;   /* calls since last reset (log keeps the first 32) */

#ifdef __cplusplus
}
#endif
#endif /* GAMECORE_OBJECTS_H */
