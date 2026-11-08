/* drone_pathfind_main @ 0x800D71D0 (1124 B) — hand decompilation from the ROM
 * disassembly. Inventory name is a guess: this is a menu/overlay screen setup
 * (text items through func_8008E26C, three 0x40-byte item records at
 * D_80110500/40/80, sound_control, race-state sync). -O3 IPA callees:
 * speed_set (f20,f22,s1,s2), func_800D6160 (t0) — see argmaps. */
#include "types.h"

extern s32 osRecvMesg(void *mq, void *msg, s32 flags);
extern s32 osJamMesg(void *mq, void *msg, s32 flags);
extern void drone_collision_avoid(void);
extern void particle_lifetime_set(s32 a);
extern void particle_velocity_set(void);
extern void *memcpy(void *d, const void *s, u32 n);
extern void *string_copy_format(void *a, s32 b, s32 c, s32 d);
extern s32 func_8008E26C(void *a, void *b, s32 c, s32 d);
extern void *func_800B24EC(void *a, void *b, s32 c, s32 d, s32 e);
extern void func_8008D870(s32 a, void *b, s32 c);
extern void func_800B5898(f32 a, void *b);
extern void func_8008B32C(void *a, void *b, f32 c);
extern s32 sound_control(s32 a, s32 b, void *c, s32 d);
extern void set_race_state(void);
extern u8 *func_80091B00(void);
extern void speed_set(f32 blend, f32 amount, s32 first, s32 second);   /* IPA f20,f22,s1,s2 */
extern void sync_entry_register(s32 a, s32 b);
extern void func_800D6160(s32 a);                                      /* IPA t0 */

extern u8 D_80117428;
extern u32 state_word_a;
extern u32 D_80110660;
extern u8 D_801102B4[];       /* 12 x 0x40 item records, D_801102B4 .. D_801105B4 */
extern u8 *D_80110290[];
extern u8 D_80140BDC;
extern u8 D_8012E700[];       /* 0x44-byte records */
extern u8 D_8011418C[];
extern u8 D_8011F6F0[], D_8011F6F8[], D_8011F6FC[];
extern s16 D_801104BA, D_801104FA, D_8011057A;
extern u8 D_80110500[], D_80110540[], D_80110580[];
extern f32 D_801241C0, D_801241C4, D_801241C8, D_801241CC, D_801241D0;
extern f32 D_80110524, D_80110528, D_8011052C;
extern f32 D_80110564, D_80110568, D_8011056C;
extern f32 D_801105A4, D_801105A8, D_801105AC;
extern s32 D_801105B4, D_801105B8;
extern u8 D_801105C0[], D_801105E4[];
extern s32 D_80110630, D_80110638, D_8011063C, D_80110640;
extern s8 D_80146114, D_80146116;
extern u8 gRaceControlData[], gRenderSync[];
extern u8 D_8011062C;

void drone_pathfind_main(void)
{
    u8 buf[0x14];
    u8 *rec;
    u32 keep;
    s32 id;
    s32 flags;
    s32 v1;
    void *s;
    u8 *msg;
    f32 ang;
    f32 blend;
    s32 n;

    D_80117428 = 1;
    drone_collision_avoid();
    if (state_word_a & 0x7C03FFFE) {
        particle_lifetime_set(0);
        keep = D_80110660;
        for (rec = D_801102B4; rec != D_801102B4 + 0x300; rec += 0x40) {
            if (*(s32 *)(rec + 4) == -1) {
                memcpy(rec + 0xC, D_8011418C, 0x24);
                s = string_copy_format(D_80110290[*(s32 *)rec], 0, (s8)(D_80140BDC - 1), 1);
                v1 = *(s32 *)rec;
                flags = (v1 == 0 || v1 == 1 || v1 == 2) ? 0x42000 : 0;
                id = func_8008E26C(s, rec + 0xC, -1, flags);
                *(s32 *)(rec + 4) = id;
                *(u32 *)(D_8012E700 + id * 0x44 + 0x3C) = keep;
            }
        }
        func_8008D870(D_801104BA, func_800B24EC(D_8011F6F0, buf, 0, (s8)(D_80140BDC - 1), 1), -1);
        func_8008D870(D_801104FA, func_800B24EC(D_8011F6F8, buf, 0, (s8)(D_80140BDC - 1), 1), -1);
        memcpy(D_80110500, D_8011418C, 0x24);
        ang = D_801241C0;
        func_800B5898(ang, D_80110500);
        D_80110528 = D_801241C4;
        D_8011052C = 100.0f;
        D_80110524 = D_801241C8;
        func_8008B32C(D_80110500, D_80110500, 0.5f);
        memcpy(D_80110540, D_8011418C, 0x24);
        func_800B5898(ang, D_80110540);
        D_80110568 = D_801241C4;
        D_8011056C = 100.0f;
        D_80110564 = D_801241CC;
        func_8008D870(D_8011057A, func_800B24EC(D_8011F6FC, buf, 0, (s8)(D_80140BDC - 1), 1), -1);
        memcpy(D_80110580, D_8011418C, 0x24);
        func_800B5898(ang, D_80110580);
        D_801105A8 = 115.0f;
        D_801105A4 = 0.0f;
        D_801105AC = 200.0f;
        D_801105B4 = 1;
        D_801105B8 = 1;
        particle_velocity_set();
        D_80110630 = sound_control(0, 0, D_801105C0, 1);
    } else {
        D_80110630 = sound_control(0, 0, D_801105E4, 2);
    }
    set_race_state();
    D_8011063C = 0;
    D_80110640 = D_80146116;
    if (D_80110638 == 1 || D_80110638 == 2) {
        osRecvMesg(gRaceControlData, 0, 1);
        msg = func_80091B00();
        msg[2] = 1;
        osJamMesg(gRaceControlData, 0, 0);
        osJamMesg(gRenderSync, msg, 0);
        blend = (f32)D_80146114 / 10.0f;
        speed_set(blend, D_801241D0, 1, 0);
        n = D_80110640;
        if (n < 12) {
            sync_entry_register(n, 1);
        } else if (n == 12) {
            if (state_word_a & 0x7C03FFFE) {
                sync_entry_register(6, 1);
            } else {
                func_800D6160(0);
            }
        }
    }
    D_8011062C = 1;
}
