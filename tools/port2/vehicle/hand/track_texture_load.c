/* track_texture_load @ 0x800F5F90 (1348 B) — hand decompilation from the ROM
 * disassembly. Inventory name is a guess: race (re)start sync — snapshot seven
 * per-player setting tables (D_801426A0.. -> D_80150DD8..), compare each
 * player's live settings with the snapshot (func_800A1910 = memcmp-like),
 * then pick the restart path. IPA callees: speed_set (f20,f22,s1,s2),
 * func_800F1210 (s2). */
#include "types.h"

extern s32 osRecvMesg(void *mq, void *msg, s32 flags);
extern s32 osJamMesg(void *mq, void *msg, s32 flags);
extern u8 *func_80091B00(void);
extern void sync_entry_register(s32 a, s32 b);
extern void speed_set(f32 blend, f32 amount, s32 first, s32 second);   /* IPA f20,f22,s1,s2 */
extern void *memcpy(void *d, const void *s, u32 n);
extern void track_lighting_setup(void);
extern void func_800F45F8(s8 *buf, u32 b);
extern void func_800F42C8(void *a);
extern void net_state_validate(void);
extern s32 func_800A1910(void *a, void *b, s32 n);
extern void func_800F2888(void);
extern void set_race_state(void);
extern void func_800F1210(s32 mode);                                   /* IPA s2 */
extern void func_800F1114(void);

extern u32 D_801461A8;
extern u8 gRaceControlData[], gRenderSync[];
extern s8 D_80146114, D_80146116;
extern f32 D_80124600;
extern u8 D_801426A0[], D_801426F0[], D_80142750[], D_80142780[], D_80142AD8[], D_80142D78[], D_80142DC0[];
extern u8 D_80150DD8[], D_80150E30[], D_80150E88[], D_80150EB8[], D_80150ED8[], D_80150F00[], D_80150F40[];
extern s32 D_80140B20;
extern u8 D_801148A4;
extern s32 gTrackDataA;
extern s8 D_80143CE8;
extern u8 D_801543D4;
extern u8 gPlayerCarState1[];
extern s8 D_80154628, D_80154640;
extern u8 D_80143EF0[];
extern u8 *D_8014A160[];      /* input_rec0 + 0x48, 0x4C stride */
extern s16 active_player_count;
extern s8 D_80142694[];
extern u8 D_80143F18[];
extern s8 D_80152570, D_8014978C;
extern s16 D_80142528;

void track_texture_load(void)
{
    s8 buf[8];
    s32 changed;
    u8 *msg;
    u8 *car;
    s32 i;
    s32 v;
    s8 keep;
    s32 add;
    f32 blend;

    changed = 0;
    D_801461A8 = 0;
    osRecvMesg(gRaceControlData, 0, 1);
    msg = func_80091B00();
    msg[2] = 1;
    osJamMesg(gRaceControlData, 0, 0);
    osJamMesg(gRenderSync, msg, 0);
    if (D_80146116 < 13) {
        sync_entry_register(5, 1);
        blend = (f32)D_80146114 / 10.0f;
        speed_set(blend, D_80124600, 1, 0);
    }
    memcpy(D_801426A0, D_80150DD8, 0x4C);
    memcpy(D_801426F0, D_80150E30, 0x34);
    memcpy(D_80142750, D_80150E88, 0x10);
    memcpy(D_80142780, D_80150EB8, 0x20);
    memcpy(D_80142AD8, D_80150ED8, 0x24);
    memcpy(D_80142D78, D_80150F00, 0x14);
    memcpy(D_80142DC0, D_80150F40, 0x18);
    track_lighting_setup();
    D_80140B20 = 0;
    D_801148A4 = 1;
    D_80143CE8 = 0;
    if (gTrackDataA == 3) {
        car = gPlayerCarState1 + D_801543D4 * 0x3B8;
        if (*(s8 *)(car + 0xEF) != 0) {
            for (i = 0; i < 6; i++) {
                buf[i] = *(s8 *)(gPlayerCarState1 + i * 0x3B8 + 0xEE);
            }
            keep = D_80154628;
            func_800F45F8(buf, *(u32 *)(car + 0xF0));
            D_80154628 = keep;
            if (*(u32 *)(*(u8 **)(D_8014A160[D_801543D4 * 19]) + 8) == 0) {
                if (D_80154628 < D_80154640 - 1) {
                    D_80143CE8 = 1;
                    func_800F42C8(D_80143EF0);
                }
            }
        }
    }
    net_state_validate();
    for (i = 0; i < active_player_count; i++) {
        v = func_800A1910(D_801426A0 + i * 0x13, D_80150DD8 + i * 0x13, 0x13) != 0;
        if (!v) v = func_800A1910(D_801426F0 + i * 13, D_80150E30 + i * 13, 13) != 0;
        if (!v) v = func_800A1910(D_80142750 + i * 4, D_80150E88 + i * 4, 4) != 0;
        if (!v) v = func_800A1910(D_80142780 + i * 8, D_80150EB8 + i * 8, 8) != 0;
        if (!v) v = func_800A1910(D_80142AD8 + i * 9, D_80150ED8 + i * 9, 9) != 0;
        if (!v) v = func_800A1910(D_80142D78 + i * 5, D_80150F00 + i * 5, 5) != 0;
        if (!v) v = func_800A1910(D_80142DC0 + i * 6, D_80150F40 + i * 6, 6) != 0;
        D_80142694[i] = v;
        if (D_80142694[i] != 0) {
            changed = 1;
        }
        D_80143F18[i] = 0;
    }
    add = (D_80152570 != 0) ? 6 : 0;
    D_80142528 = add + D_8014978C;
    if (gTrackDataA == 0 || gTrackDataA == 2 || gTrackDataA == 3) {
        func_800F2888();
    }
    set_race_state();
    if (changed) {
        func_800F1210(1);
    } else if (D_80143CE8 != 0) {
        func_800F1210(2);
    } else if (gTrackDataA == 0 || gTrackDataA == 3 || gTrackDataA == 2) {
        func_800F1210(3);
    } else {
        func_800F1114();
    }
}
