/* render_viewport_init @ 0x800FA9B4 (924 B) — hand decompilation from the ROM
 * disassembly. Per-frame race update dispatcher (scene by gTrackDataA mode),
 * then per player: pending-respawn handling on the car state (0x3B8 stride,
 * gPlayerCarState1) / track record (0x808 stride, gTrackDataB). */
#include "types.h"

extern void race_init_helper(void);
extern void camera_scene_manager(void);
extern void func_8038FCE0(void);
extern void func_80390F60(void);
extern void func_800D169C(void);
extern void render_large_objects(void);
extern void func_800F8EC8(void);
extern void hud_render(void);
extern void camera_position_update(void);
extern void save_write_data(s16 *idx, s32 a, f32 b, s32 c);
extern void func_800D5524(u8 *rec);
extern void frame_sync(s32 a, s32 b, s32 c, s32 d);
extern void camera_target_track(void *a, void *b, f32 c, f32 d, f32 e, f32 f, s32 g, s32 h, s32 i, s32 j);
extern void func_800C3578(s32 idx);
extern void func_800F8E90(s32 a);
extern void cpak_read(s32 idx);
extern void race_setup_2(s32 idx);
extern void race_setup_1(void);
extern void menu_controller_remap(void);
extern void skid_mark_render(void);

extern s32 gTrackDataA;
extern s8 D_80152744;
extern u8 gPlayerCarState1[];
extern u8 gTrackDataB[];
extern s8 D_8010FFC0;
extern u32 state_word_a;
extern s16 active_player_count;
extern u8 input_rec0[];
extern u8 gEffectEmittersArray[];
extern u8 *D_80152698[];
extern u8 D_801141B0[];
extern u32 D_801392D8[];
extern u8 D_80153E8F[];
extern s8 D_80114650;

void render_viewport_init(void)
{
    s16 idx;
    u8 *car;
    u8 *rec;
    u8 *em;
    u8 *p;
    s32 i;
    s32 v1;
    s8 slot;
    s8 a0;
    u8 st;

    race_init_helper();
    v1 = gTrackDataA;
    if (v1 == 4) {
        camera_scene_manager();
    } else if (v1 == 6) {
        func_8038FCE0();
        func_80390F60();
    } else {
        if (v1 == 5) {
            func_800D169C();
        } else {
            render_large_objects();
        }
        func_800F8EC8();
    }
    hud_render();
    camera_position_update();
    car = gPlayerCarState1;
    i = 0;
    if (D_80152744 > 0) {
        rec = gTrackDataB;
        do {
            idx = *(s16 *)(rec + 0x7C6);
            if (*(s8 *)(car + 0xED) < 0) {
                slot = *(s8 *)(car + 0x35C);
                if (!(state_word_a & 8) && idx < active_player_count) {
                    *(u16 *)(input_rec0 + idx * 0x4C + 0x40) += 1;
                }
                if (slot >= 0) {
                    em = gEffectEmittersArray + slot * 0x98;
                    a0 = *(s8 *)(car + 0x35D);
                    *(s8 *)(car + 0x35D) = 4;
                    *(s8 *)(car + 0x35E) = a0;
                    *(f32 *)(em + 0x84) = *(f32 *)(em + 0x24);
                    *(f32 *)(em + 0x88) = *(f32 *)(em + 0x28);
                    *(f32 *)(em + 0x8C) = *(f32 *)(em + 0x2C);
                }
                save_write_data(&idx, 1, 1.0f, 0);
                func_800D5524(rec);
                if (*(s8 *)(rec + 0x7CC) == 2) {
                    if (gTrackDataA == 2) {
                        p = D_80152698[*(s16 *)(rec + 0x7C6)];
                        if (p != 0 && *(s8 *)(**(u8 ***)(*(u8 **)p + 0x28) + 5) >= 0) {
                            goto after;
                        }
                    }
                    if (D_8010FFC0 != 0) {
                        frame_sync(0x2D, *(s16 *)(rec + 0x7C6), 1, 1);
                    }
                } else {
                    if (D_8010FFC0 != 0) {
                        camera_target_track(rec + 0x22C, D_801141B0, 400.0f, 0.0f, 1.0f, 0.0f, 0x2D,
                                            *(s16 *)(rec + 0x7C6), 0, 0x80);
                    }
                }
            after:
                if (gTrackDataA == 4) {
                    func_800C3578(idx);
                }
                *(s8 *)(car + 0xED) = 0;
            } else if (*(s8 *)(car + 0xED) > 0) {
                D_801392D8[idx] &= ~0x20;
                a0 = *(s8 *)(car + 0x35C);
                if (a0 >= 0) {
                    *(s8 *)(car + 0x35D) = *(s8 *)(car + 0x35E);
                    func_800F8E90(a0);
                }
                *(s8 *)(car + 0xED) = 0;
            }
            cpak_read(idx);
            st = D_80153E8F[idx * 8];
            if (st == 0 || st == 6) {
                if (gTrackDataA != 2 || idx == 0) {
                    race_setup_2(idx);
                }
            }
            i++;
            car += 0x3B8;
            rec += 0x808;
        } while (i < D_80152744);
    }
    race_setup_1();
    menu_controller_remap();
    if (D_80114650 == 0) {
        skid_mark_render();
    }
}
