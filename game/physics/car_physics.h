/* ============================================================================
 * Rush 2049 — car physics pipeline (decompiled from ROM)
 *
 * Pipeline fn 0x800E2A64 (called per car per frame from 0x800E3724):
 *   1. 0x800CF06C  phase A — wheel/suspension force pass
 *   2. 0x800E23A4  phase B — (calls 0x800BCEE4 ×2)
 *   3. 0x800E1C30  phase C — suspension geometry / spring states
 *   4. 0x800E1AA0  phase D — steering assist / anti-spin
 *   5. 0x800E15A0  phase E — throttle gating (writes +0x3F8)
 *   6. 0x800E1540  phase F — COM rescale
 *   7. 0x800E114C  phase G — force accumulation → velocity
 *   8. 0x800D0424  integrator (see car_integrate.c)
 *
 * Engine/throttle: 0x800E2AC4 (called from pre-phase 0x800E32CC)
 * Pre:  0x800E32CC (calls 0x800E31D4, 0x800E2F00, 0x800E2C70, 0x800E2AC4)
 * Post: 0x800E0B20
 *
 * Car struct: 0x808 bytes (2056), array base 0x8014A250, stride 2056.
 * ==========================================================================*/
#ifndef CAR_PHYSICS_H
#define CAR_PHYSICS_H

#include "../core/core.h"   /* u8..f32, GC_ASSERT_OFFSET */
#include <stddef.h>

typedef struct { float x, y, z; } Vec3;

/* gamecore change vs SFRush2049-decomp/src/car_physics.h (docs/041):
 * the first 16 bytes are now BYTE-EXACT to the ROM. Upstream put two 8-byte
 * host pointers at +0x0/+0x8, which shifted type2 (ROM +0x4) and clobbered
 * the ROM byte fields at +0x8..+0xB (driveType at +0x9 read by 0x800E2C70,
 * flag at +0xA read by 0x800E32CC). The car-type tables are now N64
 * addresses resolved through car_type_ptr() (physics_host.c). */
typedef struct {
    /* 0x000 */ u32 typeAddr;    /* N64 ptr: car-type table (ROCKET ZX 0x801108D0) */
    /* 0x004 */ u32 type2Addr;   /* N64 ptr: second tune table (0x801116D0)       */
    /* 0x008 */ u8  b008;
    /* 0x009 */ s8  driveType;   /* lb 9(a0) in 0x800E2C70: steer-table row       */
    /* 0x00A */ u8  preSubFlag;  /* lbu 0xA(a0) in 0x800E32CC: gates 0x800E31D4   */
    /* 0x00B */ u8  b00B;
    u8 pad00C[28];
    /* 0x028 */ Vec3 acc;
    /* 0x034 */ Vec3 contactsSrc;
    /* 0x040 */ Vec3 velLocal;
    /* 0x04C */ Vec3 angVelLocal;
    u8 pad058[28];
    /* 0x074 */ float springA;
    u8 pad078[12];
    /* 0x084 */ float springB;
    u8 pad088[8];
    /* 0x090 */ float springC;
    u8 pad094[96];
    /* 0x0F4 */ Vec3 contactsLocal2[4];
    u8 pad124[28];
    /* 0x140 */ float yawState;
    u8 pad144[52];
    /* 0x178 */ u8 contactB[0x90];
    /* 0x208 */ float f208[3];
    /* 0x214 */ Vec3 worldVecA;
    /* 0x220 */ Vec3 velWorld;
    /* 0x22C */ Vec3 pos;
    /* 0x238 */ Vec3 prevPos;
    /* 0x244 */ Vec3 contactsWorld1[4];
    /* 0x274 */ Vec3 contactsWorld2[4];
    u8 pad2A4[60];
    /* 0x2E0 */ Vec3 euler;
    /* 0x2EC */ float M[9];
    /* 0x310 */ u8 wheelStructs[4][0x24];
    u8 pad3A0[16];
    /* 0x3B0 */ float axleForceWord;
    u8 pad3B4[8];
    /* 0x3BC */ float axleRear;
    /* 0x3C0 */ float axleFront;
    u8 pad3C4[8];
    /* 0x3CC */ float engC;
    /* 0x3D0 */ float f3D0;
    u8 pad3D4[28];
    /* 0x3F0 */ float groundSpeed;
    /* 0x3F4 */ s16 steerA;
    /* 0x3F6 */ s16 steerB;
    /* 0x3F8 */ float throttle3F8;
    u8 pad3FC[8];
    /* 0x404 */ float engForce;
    /* 0x408 */ float engSpeed;
    u8 pad40C[4];
    /* 0x410 */ float engBig;
    /* 0x414 */ float engA;
    /* 0x418 */ float engB;
    /* 0x41C */ float engB2;
    /* 0x420 */ float throttleState;
    /* 0x424 */ float engD;
    /* 0x428 */ float f428;
    /* 0x42C */ float f42C;
    u8 pad430[256];
    /* 0x530 */ float f530;
    u8 pad534[88];
    /* 0x58C */ float f58C;
    u8 pad590[24];
    /* 0x5A8 */ u8 gate5A8;
    /* 0x5A9 */ u8 gate5A9;
    u8 pad5AA[18];
    /* 0x5BC */ float mass5BC;
    u8 pad5C0[12];
    /* 0x5CC */ float suspV[4];
    /* 0x5DC */ float suspA[4];
    /* 0x5EC */ float suspC[4];
    /* 0x5FC */ float suspF[4];
    /* 0x60C */ float suspP[4];
    /* 0x61C */ u16 wheelFlag[4];
    u8 pad624[16];
    /* 0x634 */ float dt;
    /* 0x638 */ float rate638;
    u8 pad63C[12];
    /* 0x648 */ float f648;
    u8 pad64C[196];
    /* 0x710 */ u32 flags710;
    u8 pad714[8];
    /* 0x71C */ float f71C;
    /* 0x720 */ float f720;
    /* 0x724 */ float f724;
    /* 0x728 */ float f728;
    /* 0x72C */ float gasFlag;
    /* 0x730 */ u8 in730;
    /* 0x731 */ u8 in731;
    /* 0x732 */ u8 in732;
    /* 0x733 */ u8 mode733;
    u8 pad734[160];
    /* 0x7D4 */ u32 flags7D4;
    u8 pad7D8[8];
    /* 0x7E0 */ u8 engFlags[8];
    u8 pad7E8[16];
    /* 0x7F8 */ float f7F8[4];
} Car;

/* ---- byte-exact layout checks (A.2 rule 4) ---- */
GC_ASSERT_OFFSET(Car, typeAddr, 0x000);
GC_ASSERT_OFFSET(Car, type2Addr, 0x004);
GC_ASSERT_OFFSET(Car, driveType, 0x009);
GC_ASSERT_OFFSET(Car, acc, 0x028);
GC_ASSERT_OFFSET(Car, velLocal, 0x040);
GC_ASSERT_OFFSET(Car, angVelLocal, 0x04C);
GC_ASSERT_OFFSET(Car, contactsLocal2, 0x0F4);
GC_ASSERT_OFFSET(Car, contactB, 0x178);
GC_ASSERT_OFFSET(Car, worldVecA, 0x214);
GC_ASSERT_OFFSET(Car, velWorld, 0x220);
GC_ASSERT_OFFSET(Car, pos, 0x22C);
GC_ASSERT_OFFSET(Car, prevPos, 0x238);
GC_ASSERT_OFFSET(Car, contactsWorld1, 0x244);
GC_ASSERT_OFFSET(Car, contactsWorld2, 0x274);
GC_ASSERT_OFFSET(Car, euler, 0x2E0);
GC_ASSERT_OFFSET(Car, M, 0x2EC);
GC_ASSERT_OFFSET(Car, wheelStructs, 0x310);
GC_ASSERT_OFFSET(Car, axleRear, 0x3BC);
GC_ASSERT_OFFSET(Car, axleFront, 0x3C0);
GC_ASSERT_OFFSET(Car, engC, 0x3CC);
GC_ASSERT_OFFSET(Car, steerA, 0x3F4);
GC_ASSERT_OFFSET(Car, engForce, 0x404);
GC_ASSERT_OFFSET(Car, engSpeed, 0x408);
GC_ASSERT_OFFSET(Car, engBig, 0x410);
GC_ASSERT_OFFSET(Car, engA, 0x414);
GC_ASSERT_OFFSET(Car, engB, 0x418);
GC_ASSERT_OFFSET(Car, engB2, 0x41C);
GC_ASSERT_OFFSET(Car, throttleState, 0x420);
GC_ASSERT_OFFSET(Car, engD, 0x424);
GC_ASSERT_OFFSET(Car, f428, 0x428);
GC_ASSERT_OFFSET(Car, f42C, 0x42C);
GC_ASSERT_OFFSET(Car, f530, 0x530);
GC_ASSERT_OFFSET(Car, f58C, 0x58C);
GC_ASSERT_OFFSET(Car, gate5A8, 0x5A8);
GC_ASSERT_OFFSET(Car, suspV, 0x5CC);
GC_ASSERT_OFFSET(Car, suspA, 0x5DC);
GC_ASSERT_OFFSET(Car, wheelFlag, 0x61C);
GC_ASSERT_OFFSET(Car, dt, 0x634);
GC_ASSERT_OFFSET(Car, flags710, 0x710);
GC_ASSERT_OFFSET(Car, f720, 0x720);
GC_ASSERT_OFFSET(Car, gasFlag, 0x72C);
GC_ASSERT_OFFSET(Car, flags7D4, 0x7D4);
GC_ASSERT_OFFSET(Car, engFlags, 0x7E0);
GC_ASSERT_OFFSET(Car, f7F8, 0x7F8);
GC_ASSERT_SIZE(Car, 0x808);

/* ---- car-type table access (physics_host.c) ----
 * The decompiled code reads `*(float*)((char*)type + off)`. car_type_ptr()
 * returns a HOST-ENDIAN float view of the N64 table at `addr`, registered
 * with physics_bind_table() or loaded from the RDRAM mirror on first use. */
void* car_type_ptr(u32 addr);
#define CAR_TYPE(car)  ((char*)car_type_ptr((car)->typeAddr))
#define CAR_TYPE2(car) ((char*)car_type_ptr((car)->type2Addr))
#define CAR_TYPE_F(car, off)  (*(float*)(CAR_TYPE(car) + (off)))
#define CAR_TYPE2_F(car, off) (*(float*)(CAR_TYPE2(car) + (off)))
/* Register a host-endian table (>= len bytes) for N64 address `addr`. */
int  physics_bind_table(u32 addr, void* host, u32 len);
/* Copy `len` bytes at `addr` from the RDRAM mirror into a new host-endian
 * table (every 4-byte word byte-swapped to host order) and bind it. */
int  physics_bind_table_from_rdram(u32 addr, u32 len);
void physics_unbind_all(void);
/* Load / store a whole car (0x808 bytes) between the RDRAM mirror and a
 * host Car: 32-bit words are converted to host order; the sub-word fields
 * (+0x8..0xB bytes, +0x3F4/+0x3F6 s16, +0x5A8/9 u8, +0x61C u16[4],
 * +0x730..0x733 u8, +0x7C6 s16, +0x7E0 u8[8], +0x488/+0x4E4 u8) are copied
 * at their exact ROM offsets. */
void physics_car_from_rdram(Car* car, u32 addr);
void physics_car_to_rdram(const Car* car, u32 addr);

/* Refresh the pipeline globals (g_minRPM, steer table, ...) from the
 * RDRAM mirror (helpers.c). */
void physics_load_globals_from_rdram(void);

/* ---- AI throttle controller (ai_driver.c) ---- */
#define CAR_AI_INDEX(car)  (*(s16*)((char*)(car) + 0x7C6))   /* lh 0x7C6 */
#define CAR_F7EC(car)      (*(float*)((char*)(car) + 0x7EC))
/* aiState: host-endian view of the 0x3B8-byte AI state for this car
 * (RDRAM 0x80152B2C + aiIndex*0x3B8); only +0x10 (desired speed) is read. */
void ai_throttle_control(Car* car, const float* aiState);
void ai_load_globals_from_rdram(void);

/* dt lives at +0x634 — a hole inside the pad624..pad660 area. Provide the
 * raw accessor used by the decompiled code. */
#define CAR_DT(car) (*(float*)((char*)(car) + 0x634))

/* ---- cross-file functions (decompiled + shims) ---- */
void car_engine_update(Car* car);   /* car_engine.c 0x800E2AC4 */
void car_input_smooth(Car* car);     /* 0x800E2F00 (helpers.c -> pa_input_smooth.c) */
void car_pre_sub(Car* car);          /* 0x800E31D4 (helpers.c -> pa_pre_sub.c) */
void car_flag_reset(Car* car);       /* 0x800CF290 (helpers.c -> pa_flag_reset.c) */
/* mirror address a host Car was loaded from (physics_host.c), 0 if none */
u32 physics_car_addr(const Car* car);

/* libultra trig, ports of the ROM's __sinf 0x80008730 / __cosf 0x800088F0
 * (helpers.c; bit-exact vs the ROM in physics/test/oracle.c). */
float gc_rom_sinf(float x);
float gc_rom_cosf(float x);
/* Test seam (helpers.c): NULL in production. When set, the callees
 * 0x800E2F00, 0x800E31D4, 0x800CF290 forward to it (else: the mirror hand
 * ports pa_input_smooth.c / pa_pre_sub.c / pa_flag_reset.c). */
extern int (*gc_physics_rom_callee)(u32 romAddr, Car* car);

/* ROM field aliases (same memory, different names in different functions) */
#define localVecA acc          /* +0x028 */
#define flags     flags710      /* +0x710 */
#define timers    suspA         /* +0x5DC, 4 floats (integrator reads/clamps only suspA[0..3]) */

#endif
