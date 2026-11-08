/* particle_collision @ 0x800B8820 (1012 B) — hand decompilation from the ROM
 * disassembly. Inventory name is a guess: same screen-setup template as
 * drone_pathfind_main (0x800D71D0) on another data block (item records
 * D_8011A994..D_8011AC94), then a cursor skip over empty slots of
 * D_8011AD40[4]. No parameters. */
#include "types.h"

extern void particle_render(void);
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

extern u8 D_80117428;
extern u32 state_word_a;
extern u32 D_8011AD88;
extern u8 D_8011A994[];       /* 12 x 0x40 item records, .. D_8011AC94 */
extern u8 *D_8011A970[];
extern u8 D_80140BDC;
extern u8 D_8012E700[];
extern u8 D_8011418C[];
extern u8 D_8012268C[], D_80122694[], D_80122698[];
extern s16 D_8011AB9A, D_8011ABDA, D_8011AC5A;
extern u8 D_8011ABE0[], D_8011AC20[], D_8011AC60[];
extern f32 D_80123DE4, D_80123DE8, D_80123DEC, D_80123DF0;
extern f32 D_8011AC04, D_8011AC08, D_8011AC0C;
extern f32 D_8011AC44, D_8011AC48, D_8011AC4C;
extern f32 D_8011AC84, D_8011AC88, D_8011AC8C;
extern s32 D_8011AC94, D_8011AC98;
extern u8 D_8011ACA0[], D_8011ACE8[];
extern s32 D_8011AD34, D_8011AD3C, D_8011AD44, D_8011AD4C, D_8011AD50;
extern s8 D_8011AD40[];
extern s8 D_8014611B, D_8014611C;
extern u8 D_8011AD30, D_8011AD54, D_8011AD58, D_8011AD5C;

void particle_collision(void)
{
    u8 buf[0x14];
    u8 *rec;
    u32 keep;
    s32 id;
    s32 flags;
    s32 v1;
    void *s;
    f32 ang;
    s32 idx;

    D_80117428 = 1;
    particle_render();
    if (state_word_a & 0x7C03FFFE) {
        particle_lifetime_set(0);
        keep = D_8011AD88;
        for (rec = D_8011A994; rec != D_8011A994 + 0x300; rec += 0x40) {
            if (*(s32 *)(rec + 4) == -1) {
                memcpy(rec + 0xC, D_8011418C, 0x24);
                s = string_copy_format(D_8011A970[*(s32 *)rec], 0, (s8)(D_80140BDC - 1), 1);
                v1 = *(s32 *)rec;
                flags = (v1 == 0 || v1 == 1 || v1 == 2) ? 0x42000 : 0;
                id = func_8008E26C(s, rec + 0xC, -1, flags);
                *(s32 *)(rec + 4) = id;
                *(u32 *)(D_8012E700 + id * 0x44 + 0x3C) = keep;
            }
        }
        func_8008D870(D_8011AB9A, func_800B24EC(D_8012268C, buf, 0, (s8)(D_80140BDC - 1), 1), -1);
        func_8008D870(D_8011ABDA, func_800B24EC(D_80122694, buf, 0, (s8)(D_80140BDC - 1), 1), -1);
        memcpy(D_8011ABE0, D_8011418C, 0x24);
        ang = D_80123DE4;
        func_800B5898(ang, D_8011ABE0);
        D_8011AC08 = D_80123DE8;
        D_8011AC0C = 100.0f;
        D_8011AC04 = D_80123DEC;
        func_8008B32C(D_8011ABE0, D_8011ABE0, 0.5f);
        memcpy(D_8011AC20, D_8011418C, 0x24);
        func_800B5898(ang, D_8011AC20);
        D_8011AC48 = D_80123DE8;
        D_8011AC4C = 100.0f;
        D_8011AC44 = D_80123DF0;
        func_8008D870(D_8011AC5A, func_800B24EC(D_80122698, buf, 0, (s8)(D_80140BDC - 1), 1), -1);
        memcpy(D_8011AC60, D_8011418C, 0x24);
        func_800B5898(ang, D_8011AC60);
        D_8011AC88 = 115.0f;
        D_8011AC84 = 0.0f;
        D_8011AC8C = 200.0f;
        D_8011AC94 = 1;
        D_8011AC98 = 1;
        particle_velocity_set();
        D_8011AD34 = sound_control(0, 0, D_8011ACA0, 2);
    } else {
        D_8011AD34 = sound_control(0, 0, D_8011ACE8, 2);
    }
    D_8011AD4C = D_8014611C;
    D_8011AD50 = D_8014611B;
    set_race_state();
    idx = D_8011AD44;
    if (D_8011AD40[idx] == 0) {
        for (;;) {
            idx++;
            D_8011AD44 = idx;
            if (idx >= 4) {
                D_8011AD44 = 0;
                break;
            }
            if (D_8011AD40[idx] != 0) {
                break;
            }
        }
    }
    D_8011AD54 = 0;
    D_8011AD58 = 0;
    D_8011AD5C = 0;
    D_8011AD3C = 0;
    D_8011AD30 = 1;
}
