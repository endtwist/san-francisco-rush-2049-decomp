/* gamecore/race/race_init.c — hand decompilation of the race/car init
 * 0x800EC2F8 (1,564 bytes, ROM 0x800EC2F8..0x800EC913; docs/066 sec. 9).
 * The generated port calls it `world_physics_tick` (a misnomer from the
 * symbol file): it runs once at race setup and rebuilds every car (0x808
 * bytes at 0x8014A250) and race record (0x3B8 bytes at 0x80152818) from the
 * slot table 0x80153E88 (8 bytes per slot: +1 body, +2..+4 options, +5
 * grid place, +6 flags (0x80 = present), +7 owner kind: 0 = drone (AI,
 * car+0x7CA set), 6 = the local player in every captured race/battle/stunt
 * dump, 7 = an absent battle/stunt slot; < 6 -> car+0x7CC = 1, else 2 =
 * driven from an input struct).
 *
 * Per slot i < s16 0x801543CA:
 *   car zeroed except the f32 at +0x718; record zeroed;
 *   car+0 = u32 0x80110D08; car+0x7CA = (kind == 0); rec+0x35E = 2,
 *   +0x35C = -1, +0x35D = +0x35E; rec+0x100 = -(kind == 6 ? 6 - i :
 *   i - s16 0x8014A108 + 1) as f32; car+0x7EB = car+0x7EA = 1, rec+0x309 =
 *   car+0x7EB, rec+0x311 = -1, car+0x7E6 = 0, car+0x7EC = car+0x7F0 = 1.0,
 *   rec+0x104 = -100.0, car+0x400 = 1.0, car+0x7C4 = 0, car+0x6C4 = -1,
 *   rec+0x358 = 0, car+0x3FC = -1; 0x800B27E4(rec);
 *   car+0x7C8 = (flags & 0x80) != 0; if set:
 *     car[count s8 0x80152744 ++]+0x7C6 = i; rec+0x35B = i; rec+0xEE =
 *     place; car+0x7CC = kind < 6 ? 1 : 2; kind >= 6: rec+0x380 = the input
 *     struct 0x8014A118 + i*0x4C, and s8 0x80146180[i] 1 / 2 sets rec+0xE8 =
 *     car+0x7D4 = 0x70 / 0x10;
 *     rec+0x380 set: car+8 = body, +9 = input+0x42, +10 = (+9 & 1) ^ 1,
 *       +11..+15 from the five 13-byte-row tables 0x8011103C, 0x80111080,
 *       0x8011119C, 0x80111230, 0x8011157C at row car+0x7C6 + 1, column
 *       body; car+0x7CD..+0x7CF = options; car+0x7DD = 1; rec+0xEC = 1;
 *     else car+0x7CA: the same from row 0, except +9 = 0, +10 = 1 and +12 =
 *       car+0x7C6 & 3;
 *     car+0x7E2 = 0, car+0x7E4 = next checkpoint after 0 (inlined
 *     0x800B930C: index + 1 == s16 0x80151CF0 ? s16 0x80151CEA : index + 1);
 *     0x800EC270(car, rec) (race_record_init);
 *     neither: the 16-byte bounds row 0x8011F844[body] (front, rear, side,
 *       height) gives the box corners car+0xF4..+0x120 and the radius
 *       car+0x654 = sqrt(max(front, rear)^2 + side^2 + height^2).
 * Slots count..5: car+0x7CA = (kind == 0), car+0x7CC = 0, car+0x7C8 = 0.
 * Attract (state 0x801174B4 & 8): car 0 +9 = 0, +10 = 1.
 * Then s8 0x80152015 = 0; AI schedule row s16 0x80153E84 = s16 0x8015274C
 * (+7 with 2+ local players s16 0x80153FD2), 0x80153F08 = that row,
 * column 0x80153F24 = -1, cursor 0x80153F40 = 0.
 *
 * The tables are read from the mirror (no ROM data compiled in); 1.0,
 * -100.0, 0x70, 0x10 are ROM immediates. The byte loops are the ROM's
 * memset loops (byte stores), written as loops of byte stores. */
#include "ported/rt/pp_rt.h"
#include "race/race.h"
#include <math.h>

#define G_NCARS     0x80152744u   /* s8 active car count (rebuilt here) */
#define G_NSLOTS    0x801543CAu   /* s16 */
#define G_CARS      0x8014A250u
#define G_PREC      0x80152818u
#define G_SLOTS     0x80153E88u
#define G_CAR_OBJ   0x80110D08u
#define G_NHUMANS   0x8014A108u
#define G_INPUT     0x8014A118u
#define G_PADKIND   0x80146180u   /* s8[] */
#define G_ROUTE     0x80151CE8u   /* +2 first, +8 count (s16) */
#define G_BOUNDS    0x8011F844u
#define G_STATE     0x801174B4u

static const u32 tab_addr[5] = { 0x8011103Cu, 0x80111080u, 0x8011119Cu, 0x80111230u, 0x8011157Cu };   /* ROM addresses (lui/lb immediates) */

static s8 tab(int t, s32 row, u32 car)
{
    return pp_ld_s8(tab_addr[t] + (u32)(row * 13) + pp_ld_u8(car + 8));
}

static void set_options(u32 car, u32 rec, u32 slot)
{
    pp_st_s8(car + 0x7CD, (s8)pp_ld_u8(slot + 2));
    pp_st_s8(car + 0x7CE, (s8)pp_ld_u8(slot + 3));
    pp_st_s8(car + 0x7CF, (s8)pp_ld_u8(slot + 4));
    pp_st_s8(car + 0x7DD, 1);
    pp_st_s8(rec + 0xEC, 1);
}

static void init_slot(s32 i)
{
    u32 car = G_CARS + (u32)i * 0x808u, rec = G_PREC + (u32)i * 0x3B8u, slot = G_SLOTS + (u32)i * 8u;
    f32 keep = pp_ld_f32(car + 0x718);
    for (u32 j = 0; j < 0x808u; j++) pp_st_s8(car + j, 0);
    pp_st_f32(car + 0x718, keep);
    for (u32 j = 0; j < 0x3B8u; j++) pp_st_s8(rec + j, 0);

    pp_st_s16(car + 0x7CA, (s16)(pp_ld_u8(slot + 7) == 0));
    pp_st_u32(car, pp_ld_u32(G_CAR_OBJ));
    pp_st_s8(rec + 0x35E, 2);
    pp_st_s8(rec + 0x35C, -1);
    pp_st_s8(rec + 0x35D, pp_ld_s8(rec + 0x35E));
    s32 grid = pp_ld_u8(slot + 7) == 6 ? 6 - i : i - pp_ld_s16(G_NHUMANS) + 1;
    pp_st_f32(rec + 0x100, (f32)(-grid));
    pp_st_s8(car + 0x7EB, 1);
    pp_st_s8(car + 0x7EA, 1);
    pp_st_s8(rec + 0x311, -1);
    pp_st_s8(rec + 0x309, pp_ld_s8(car + 0x7EB));
    pp_st_s16(car + 0x7E6, 0);
    pp_st_f32(car + 0x7EC, 1.0f);
    pp_st_f32(car + 0x7F0, 1.0f);
    pp_st_f32(rec + 0x104, -100.0f);
    pp_st_f32(car + 0x400, 1.0f);
    pp_st_s16(car + 0x7C4, 0);
    pp_st_s16(car + 0x6C4, -1);
    pp_st_s8(rec + 0x358, 0);
    pp_st_s32(car + 0x3FC, -1);
    pp_call_v(0x800B27E4u, "i", "func_800B27E4", 1, pp_ai(rec));

    pp_st_s16(car + 0x7C8, (s16)((pp_ld_u8(slot + 6) & 0x80u) != 0));
    if (pp_ld_s16(car + 0x7C8) == 0) return;

    s32 n = pp_ld_s8(G_NCARS);
    pp_st_s16(G_CARS + (u32)(n * 0x808) + 0x7C6, (s16)i);
    pp_st_s8(G_NCARS, (s8)(n + 1));
    pp_st_s8(rec + 0x35B, (s8)i);
    pp_st_s8(rec + 0xEE, (s8)pp_ld_u8(slot + 5));
    pp_st_s8(car + 0x7CC, (s8)(pp_ld_u8(slot + 7) < 6 ? 1 : 2));
    if (pp_ld_s8(car + 0x7CC) == 2) {
        pp_st_u32(rec + 0x380, G_INPUT + (u32)i * 0x4Cu);
        s32 k = pp_ld_s8(G_PADKIND + (u32)i);
        if (k == 1) { pp_st_s32(rec + 0xE8, 0x70); pp_st_s32(car + 0x7D4, 0x70); }
        else if (k == 2) { pp_st_s32(rec + 0xE8, 0x10); pp_st_s32(car + 0x7D4, 0x10); }
    }
    if (pp_ld_u32(rec + 0x380) != 0) {
        s32 row = pp_ld_s16(car + 0x7C6) + 1;
        pp_st_s8(car + 8, (s8)pp_ld_u8(slot + 1));
        pp_st_s8(car + 9, (s8)pp_ld_u8(pp_ld_u32(rec + 0x380) + 0x42));
        pp_st_s8(car + 10, (s8)((pp_ld_s8(car + 9) & 1) ^ 1));
        for (int t = 0; t < 5; t++) pp_st_s8(car + 11 + (u32)t, tab(t, row, car));
        set_options(car, rec, slot);
    } else if (pp_ld_s16(car + 0x7CA) != 0) {
        pp_st_s8(car + 8, (s8)pp_ld_u8(slot + 1));
        pp_st_s8(car + 9, 0);
        pp_st_s8(car + 10, 1);
        pp_st_s8(car + 11, tab(0, 0, car));
        pp_st_s8(car + 12, (s8)(pp_ld_s16(car + 0x7C6) & 3));
        pp_st_s8(car + 13, tab(2, 0, car));
        pp_st_s8(car + 14, tab(3, 0, car));
        pp_st_s8(car + 15, tab(4, 0, car));
        set_options(car, rec, slot);
    }
    pp_st_s16(car + 0x7E2, 0);
    s32 nx = pp_ld_s16(car + 0x7E2) + 1;                 /* inlined 0x800B930C */
    if (nx == pp_ld_s16(G_ROUTE + 8)) nx = pp_ld_s16(G_ROUTE + 2);
    pp_st_s16(car + 0x7E4, (s16)nx);
    pp_call_v(0x800EC270u, "ii", "race_record_init", 2, pp_ai(car), pp_ai(rec));
    if (pp_ld_u32(rec + 0x380) == 0 && pp_ld_s16(car + 0x7CA) == 0) {
        u32 b = G_BOUNDS + (u32)pp_ld_u8(car + 8) * 16u;
        f32 v;
        v = pp_ld_f32(b + 8);   pp_st_f32(car + 0x10C, v); pp_st_f32(car + 0xF4, v);
        v = -pp_ld_f32(b + 8);  pp_st_f32(car + 0x118, v); pp_st_f32(car + 0x100, v);
        v = pp_ld_f32(b + 12);  pp_st_f32(car + 0x104, v); pp_st_f32(car + 0xF8, v);
        v = pp_ld_f32(b + 12);  pp_st_f32(car + 0x11C, v); pp_st_f32(car + 0x110, v);
        v = pp_ld_f32(b + 0);   pp_st_f32(car + 0x108, v); pp_st_f32(car + 0xFC, v);
        v = -pp_ld_f32(b + 4);  pp_st_f32(car + 0x120, v); pp_st_f32(car + 0x114, v);
        f32 front = pp_ld_f32(b + 0), rear = pp_ld_f32(b + 4);
        f32 m = front > rear ? front : rear;
        f32 side = pp_ld_f32(b + 8), h = pp_ld_f32(b + 12);
        pp_st_f32(car + 0x654, sqrtf(m * m + side * side + h * h));
    }
}

/* 0x800EC2F8 */
void race_init(void)
{
    pp_st_s8(G_NCARS, 0);
    s32 i;
    for (i = 0; i < pp_ld_s16(G_NSLOTS); i++) init_slot(i);
    for (i = pp_ld_s16(G_NSLOTS); i < 6; i++) {
        u32 car = G_CARS + (u32)i * 0x808u;
        pp_st_s16(car + 0x7CA, (s16)(pp_ld_u8(G_SLOTS + (u32)i * 8u + 7) == 0));
        pp_st_s8(car + 0x7CC, 0);
        pp_st_s16(car + 0x7C8, 0);
    }
    if (pp_ld_u32(G_STATE) & 8u) {
        pp_st_s8(G_CARS + 9, 0);
        pp_st_s8(G_CARS + 10, 1);
    }
    pp_st_s8(0x80152015u, 0);
    pp_st_s16(0x80153E84u, pp_ld_s16(0x8015274Cu));
    if (pp_ld_s16(0x80153FD2u) >= 2) pp_st_s16(0x80153E84u, (s16)(pp_ld_s16(0x80153E84u) + 7));
    pp_st_s16(0x80153F08u, pp_ld_s16(0x80153E84u));
    pp_st_s16(0x80153F24u, -1);
    pp_st_s16(0x80153F40u, 0);
}
