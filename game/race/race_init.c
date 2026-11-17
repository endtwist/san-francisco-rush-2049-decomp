/*
 * race_init — race and car set-up at the start of a race.
 *
 * Rebuilds every car (0x808 bytes each, from 0x8014A250) and race record (0x3B8
 * bytes each, from 0x80152818) from the slot table at 0x80153E88: eight bytes per
 * slot (body, options, grid place, flags with 0x80 = present, owner kind). Owner
 * kind 0 is a drone (AI), 6 a local player and 7 an absent battle or stunt slot;
 * the others are driven from an input struct. Each present slot gets its start
 * point, bounds and radius from the body's box, and then the AI schedule is set.
 *
 * ROM: 0x800EC2F8 (1564 bytes)
 */
#include "runtime/pp_rt.h"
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
    pp_st_f32(rec + 0x100, (f32)-grid);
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
    pp_call_v(0x800B27E4u, "i", "car_slots_clear", 1, pp_ai(rec));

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
        u32 b = G_BOUNDS + pp_ld_u8(car + 8) * 16u;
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
