/* game/crash/crash_effect.c — hand decompilation of the car effect spawner 0x8008EA10
 * (ROM 0x8008EA10..0x8008FFB7, 5544 bytes; the decomp label "entity_spawn_init" and its
 * game.c draft are wrong), docs/078.
 *
 *   void crash_effect_spawn(s32 slot, u32 type, s32 alt, u32 vec)
 *
 * Spawns the particle entities of one car effect: type 5 = the wreck explosion (caller
 * 0x80090308, from the explosion start 0x800AF06C that the race frame update runs when the
 * wreck timer has set rec+0xED = -1), types 0..4 = the per-frame wheel / exhaust effects of
 * 0x800B0180 (the decomp label "cpak_read" is wrong; with alt != 0 they go to 0x8008E408
 * instead), types 6 / 7 = the trail effects of 0x800924F4 (vec = 3 offsets along the body
 * axes). slot: s16 in a0; car = 0x8014A250 + slot*0x808, rec = 0x80152818 + slot*0x3B8.
 *
 * Flow (ROM statement order; the RNG is the game's LCG at 0x8011735C: seed = seed *
 * 0x41C64E6D + 0x3039, value = (seed >> 16) & 0x7FFF, as an f32 / 32768):
 *  - the six colour words 0x8011749C..0x801174B0 are copied first (the ROM keeps them on
 *    its stack); sub = u16 car+0x61C + type*2;
 *  - s8 0x80143F14 == 0 and type < 4 and !alt: return;
 *  - speed v = |(s16)(s16 rec+0xF8 >> 2)|; sub == 8 and type < 5: return; v < 10 and type
 *    < 4: return; alt: 0x8008E408(slot, type), return;
 *  - count: type 5: 5. type 4: the car-flag word 0x801392D8[slot] bits 0x40 / 0x80 /
 *    0x80000 are toggled and return, else 1. Other types: s16 0x8014A108 (humans) >= 3:
 *    return; 1 / 2 (v >= 85) / 3 (>= 100) / 4 (>= 115); types >= 6: 1 unless the flag bit
 *    (6: 0x4000, 7: 0x8000) is set (then + 5), + 3 when v >= 150 and count != 1;
 *  - per particle: entity 0x8008E3C0(0x8013F1E0) (none: return), +0x50 = type << 17,
 *    +0x54 = slot, +0x40 = [0x80123960]; the model (0x8008E26C with the OBJS index from
 *    0x80142958 / 0x80142946 / 0x80142948[rand 0..7], flags 0x52000) -> +0x34, +0x56;
 *    lifetime +0x3C; velocity +0x44..+0x4C from rec+0x14..+0x1C (x 1/8, type 4: x 1/16,
 *    types >= 6: x 1/2); the per-type statements (jump table 0x80123970: flag toggles,
 *    type 4's random offset around the car, type 5's 0x8008D870 + random offset); the
 *    position (types < 4: behind the wheel, rec+0x74 + type*12 .. car+0x75C + type*4;
 *    types >= 6: from vec and the body axes, interpolated from the previous particle
 *    for the 2nd.. one); 0x8008B0D8(model, 0, 15); 0x8008AE8C(model, 0, 1 << rec+0x35C)
 *    for a marked car (rec+0x35D 0 / 1); the colour word of the model record
 *    0x8012E700 + idx*0x44 + 0x3C (types >= 6: per-car table 0x80111299; type 4: the
 *    fading byte 0x8013A020[slot]); entity +0x28..+0x30 = position.
 * Every f32 constant that the ROM loads from .rodata is read from the mirror at its
 * address; the others are lui immediates. The frame is the ROM's (PP_FRAME_ROM 0x2D8):
 * the previous-particle position of types 6 / 7 lives at sp+0x29C and is read back from
 * there, as the ROM does. Not mirrored: the spill of a0 into the caller's home slot. */
#include "crash/crash.h"

#define G_HUMANS   0x8014A108u   /* s16 */
#define G_CARFLAGS 0x801392D8u   /* u32[slot] */
#define G_SEED     0x8011735Cu
#define G_MODELS   0x8012E700u   /* model records, stride 0x44 */
#define G_POOL     0x8013F1E0u
#define G_PREC     0x80152818u
#define G_CARS     0x8014A250u
/* the model flags 0x52000 every 0x8008E26C call passes are lui 5 / ori 0x2000 */

static u32 rng(void)
{
    u32 s = pp_ld_u32(G_SEED) * (0x41C6u << 16 | 0x4E6Du) + 0x3039u;   /* lui 0x41C6 / ori 0x4E6D */
    pp_st_u32(G_SEED, s);
    return (s >> 16) & 0x7FFFu;
}
static f32 rf(u32 r) { return (f32)(s32)r; }
static u32 model_rec(u32 idx) { return G_MODELS + idx * 0x44u; }

/* car-flag bit toggle of cases 0-3, 6, 7: set -> clear; clear -> set + entity +0x50 |= 1 */
static void flag_toggle(u32 slot, u32 bit, u32 ent)
{
    u32 a = G_CARFLAGS + slot * 4u, v = pp_ld_u32(a);
    if (v & bit) { pp_st_u32(a, v & ~bit); return; }
    pp_st_u32(a, v | bit);
    pp_st_u32(ent + 0x50, pp_ld_u32(ent + 0x50) | 1u);
}

void crash_effect_spawn(s32 slot_w, u32 type, s32 alt, u32 vec)
{
    PP_FRAME_ROM(sp, 0x2D8);
    const f32 half = 0.5f, k32768 = 32768.0f;
    s32 slot = (s16)slot_w;
    u32 car = G_CARS + (u32)slot * 0x808u;
    u32 rec = G_PREC + (u32)slot * 0x3B8u;
    s16 sub = (s16)pp_ld_u16(car + 0x61C + type * 2u);
    u32 col[6];
    for (int k = 0; k < 6; k++) col[k] = pp_ld_u32(0x8011749Cu + 4u * (u32)k);   /* sp+0x274..0x260 */
    if (pp_ld_s8(0x80143F14u) == 0 && type < 4 && alt == 0) return;
    s32 v = (s16)(pp_ld_s16(rec + 0xF8) >> 2);
    f32 fv = rf((u32)v); fv = fv < 0.0f ? -fv : fv;
    s32 count = 1;
    if (sub == 8 && type < 5) return;
    v = (s16)(s32)fv;
    if (v < 10 && type < 4) return;
    pp_st_s16(sp + 0x296, 1);                       /* first particle */
    f32 spread = type < 6 ? 2.25f : 0.75f;          /* sp+0x2B4 */
    if (alt != 0) { pp_call_v(0x8008E408u, "ii", "car_wheel_fx_spawn", 2, pp_ai((u32)slot), pp_ai(type)); return; }
    if (type == 5) count = 5;
    else if (type >= 4 && type < 6) {               /* type 4 */
        u32 a = G_CARFLAGS + (u32)slot * 4u, w = pp_ld_u32(a);
        if (w & 0x40) { w &= ~0x40u; pp_st_u32(a, w); pp_st_u32(a, w | 0x80u); return; }
        if (w & 0x80) {
            w &= ~0x80u; pp_st_u32(a, w);
            if (pp_ld_s16(G_HUMANS) < 3) return;
            pp_st_u32(a, w | 0x80000u); return;
        }
        if (w & 0x80000u) { pp_st_u32(a, w & ~0x80000u); return; }   /* lui 0xFFF7 / ori 0xFFFF */
    } else {
        if (!(pp_ld_s16(G_HUMANS) < 3)) return;
        if (!(v < 115)) count = 4;
        else if (!(v < 100)) count = 3;
        else if (!(v < 85)) count = 2;
        if (type >= 6) {
            u32 w = pp_ld_u32(G_CARFLAGS + (u32)slot * 4u);
            if (type == 6 && !(w & 0x4000)) count = 1;
            else if (type != 7) count += 5;
            else if (w & 0x8000) count += 5;
            else count = 1;
            if (!(v < 150) && count != 1) count += 3;
        }
    }
    for (s32 i = 0; i != count; i++) {
        f32 x, y, z;
        u32 ent = pp_call_i(0x8008E3C0u, "i", "obj_pool_alloc", 1, pp_ai(G_POOL));
        if (ent == 0) return;
        pp_st_u32(ent + 0x50, type << 17);
        pp_st_s16(ent + 0x54, (s16)slot);
        pp_st_f32(ent + 0x40, pp_ld_f32(0x80123960u));
        if (type == 5) {
            pp_st_s16(ent + 0x56, -1);
            u32 m = pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(pp_ld_u16(0x80142958u)), pp_ai(ent + 4), pp_ai((u32)-1), pp_ai(5u << 16 | 0x2000u));
            pp_st_u32(ent + 0x34, m);
            pp_st_f32(model_rec(m) + 0x10, pp_ld_f32(0x80123964u));
        } else {
            s32 vn = pp_ld_s8(0x8014978Cu);
            u32 m;
            if (pp_ld_s8(0x80156994u) == 0 && vn >= 0 && vn < 6) {
                pp_st_s16(ent + 0x56, 0);
                m = pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(pp_ld_u16(0x80142946u)), pp_ai(ent + 4), pp_ai((u32)-1), pp_ai(5u << 16 | 0x2000u));
            } else {
                f32 r = rf(rng()) * 8.0f;
                pp_st_s16(ent + 0x56, (s16)(s32)(r / k32768));
                m = pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(pp_ld_u16(0x80142948u + (u32)pp_ld_s16(ent + 0x56) * 2u)),
                              pp_ai(ent + 4), pp_ai((u32)-1), pp_ai(5u << 16 | 0x2000u));
            }
            pp_st_u32(ent + 0x34, m);
        }
        /* lifetime */
        if (type >= 6) {
            f32 r = rf(rng()) * pp_ld_f32(0x80123968u);
            pp_st_f32(ent + 0x3C, r / k32768 + pp_ld_f32(0x8012396Cu));
        } else if (count == 1) {
            pp_st_f32(ent + 0x3C, rf(rng()) * 1.5f / k32768 + 0.5f);
        } else if (type == 5) {
            pp_st_f32(ent + 0x3C, rf(rng()) * 2.25f / k32768 + half);
        } else {
            pp_st_f32(ent + 0x3C, rf(rng()) * 0.25f / k32768 + 0.5f);
        }
        /* velocity */
        if (type < 5) {
            pp_st_f32(ent + 0x44, pp_ld_f32(rec + 0x14));
            pp_st_f32(ent + 0x48, pp_ld_f32(rec + 0x18));
            f32 a = pp_ld_f32(ent + 0x44) * 0.125f;
            pp_st_f32(ent + 0x4C, pp_ld_f32(rec + 0x1C));
            f32 b = pp_ld_f32(ent + 0x48) * 0.125f;
            f32 c = pp_ld_f32(ent + 0x4C) * 0.125f;
            pp_st_f32(ent + 0x44, a); pp_st_f32(ent + 0x48, b); pp_st_f32(ent + 0x4C, c);
            if (type == 4) {
                a = pp_ld_f32(ent + 0x44) * half; b = pp_ld_f32(ent + 0x48) * half; c = pp_ld_f32(ent + 0x4C) * half;
                pp_st_f32(ent + 0x44, a); pp_st_f32(ent + 0x48, b); pp_st_f32(ent + 0x4C, c);
            }
        } else if (type >= 6) {
            pp_st_f32(ent + 0x44, pp_ld_f32(rec + 0x14));
            pp_st_f32(ent + 0x48, pp_ld_f32(rec + 0x18));
            f32 a = pp_ld_f32(ent + 0x44) * half;
            pp_st_f32(ent + 0x4C, pp_ld_f32(rec + 0x1C));
            f32 b = pp_ld_f32(ent + 0x48) * half;
            f32 c = pp_ld_f32(ent + 0x4C) * half;
            pp_st_f32(ent + 0x44, a); pp_st_f32(ent + 0x48, b); pp_st_f32(ent + 0x4C, c);
        }
        /* per type (jump table 0x80123970) */
        x = pp_ld_f32(sp + 0x2C4); y = pp_ld_f32(sp + 0x2C8); z = pp_ld_f32(sp + 0x2CC);
        switch (type) {
        case 0: flag_toggle((u32)slot, 1, ent); break;
        case 1: flag_toggle((u32)slot, 2, ent); break;
        case 2: flag_toggle((u32)slot, 4, ent); break;
        case 3: flag_toggle((u32)slot, 8, ent); break;
        case 4: {
            u32 a = G_CARFLAGS + (u32)slot * 4u;
            pp_st_u32(a, pp_ld_u32(a) | 0x40u);
            if (pp_ld_s16(G_HUMANS) == 1) pp_st_f32(ent + 0x3C, pp_ld_f32(ent + 0x3C) + half);
            u32 w = pp_ld_u32(a);
            if (!(w & 0x20)) { pp_st_u32(a, w | 0x20u); pp_st_u8(0x8013A020u + (u32)slot, 0xAF); w = pp_ld_u32(a); }
            if (w & 0x10) pp_st_u32(a, w & ~0x10u);
            else { pp_st_u32(a, w | 0x10u); pp_st_u32(ent + 0x50, pp_ld_u32(ent + 0x50) | 1u); }
            x = pp_ld_f32(rec + 8); y = pp_ld_f32(rec + 0xC); z = pp_ld_f32(rec + 0x10);
            u32 r1 = rng(), r2 = rng(), r3 = rng(), r4 = rng(), r5 = rng(), r6 = rng(), r7 = rng();
            x = (rf(r1) * 5.0f / k32768 - 2.5f) * pp_ld_f32(rec + 0x2C) + x;
            y = (rf(r2) * 5.0f / k32768 - 2.5f) * pp_ld_f32(rec + 0x30) + y;
            z = (rf(r3) * 5.0f / k32768 - 2.5f) * pp_ld_f32(rec + 0x34) + z;
            x = (rf(r4) * 7.0f / k32768 - 3.5f) * pp_ld_f32(rec + 0x44) + x;
            y = (rf(r5) * 7.0f / k32768 - 3.5f) * pp_ld_f32(rec + 0x48) + y;
            z = (rf(r6) * 7.0f / k32768 - 3.5f) * pp_ld_f32(rec + 0x4C) + z;
            f32 h = pp_ld_f32(0x8011744Cu + pp_ld_u8(car + 8) * 4u);
            x = h * pp_ld_f32(rec + 0x38) + x;
            y = h * pp_ld_f32(rec + 0x3C) + y;
            y = y + 0.75f;
            z = h * pp_ld_f32(rec + 0x40) + z;
            pp_st_f32(model_rec(pp_ld_u32(ent + 0x34)) + 0xC, rf(r7) * half / k32768 + 0.75f);
            break;
        }
        case 5: {
            pp_st_f32(model_rec(pp_ld_u32(ent + 0x34)) + 0xC, pp_ld_f32(0x80123990u));
            u32 h = pp_ld_u16(0x8013F380u + (u32)i * 2u);
            u32 p = (h & 0x3FFu) * 36u + pp_ld_u32(0x80151AE8u + (u32)((s32)h >> 10) * 8u);
            pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s32)pp_ld_s16(ent + 0x36)), pp_ai(p), pp_ai((u32)-1));
            x = pp_ld_f32(rec + 8); y = pp_ld_f32(rec + 0xC); z = pp_ld_f32(rec + 0x10);
            pp_st_f32(ent + 0x44, rf(rng()) * 4.0f / k32768 - 2.0f);
            pp_st_f32(ent + 0x4C, rf(rng()) * 8.0f / k32768 - 4.0f);
            f32 ex = pp_ld_f32(ent + 0x44);
            x = ex * pp_ld_f32(rec + 0x2C) + x;
            y = pp_ld_f32(ent + 0x44) * pp_ld_f32(rec + 0x30) + y;
            z = pp_ld_f32(ent + 0x44) * pp_ld_f32(rec + 0x34) + z;
            x = pp_ld_f32(ent + 0x4C) * pp_ld_f32(rec + 0x44) + x;
            y = pp_ld_f32(ent + 0x4C) * pp_ld_f32(rec + 0x48) + y;
            z = pp_ld_f32(ent + 0x4C) * pp_ld_f32(rec + 0x4C) + z;
            f32 hh = pp_ld_f32(0x8011744Cu + pp_ld_u8(car + 8) * 4u);
            x = hh * pp_ld_f32(rec + 0x38) + x;
            y = hh * pp_ld_f32(rec + 0x3C) + y;
            z = hh * pp_ld_f32(rec + 0x40) + z;
            break;
        }
        case 6: flag_toggle((u32)slot, 0x1000, ent); break;
        case 7: flag_toggle((u32)slot, 0x2000, ent); break;
        default: break;
        }
        if (type < 4) {
            /* behind the wheel: -2 - i * 2.25 along the body's forward row */
            f32 f0 = -2.0f - rf((u32)i) * spread;
            u32 r1 = rng(), r2 = rng(), r3 = rng(), r4 = rng();
            x = pp_ld_f32(rec + 0x44) * f0;
            y = pp_ld_f32(rec + 0x48) * f0;
            z = pp_ld_f32(rec + 0x4C) * f0;
            u32 w = rec + type * 12u;
            x = pp_ld_f32(w + 0x74) + x;
            y = pp_ld_f32(w + 0x78) + y;
            z = pp_ld_f32(w + 0x7C) + z;
            x = (rf(r1) * 2.0f / k32768 - 1.0f) * pp_ld_f32(rec + 0x2C) + x;
            y = (rf(r2) * 2.0f / k32768 - 1.0f) * pp_ld_f32(rec + 0x30) + y;
            f32 dz = (rf(r3) * 2.0f / k32768 - 1.0f) * pp_ld_f32(rec + 0x34);
            y = y + pp_ld_f32(car + 0x75C + type * 4u);
            z = dz + z;
            pp_st_f32(model_rec(pp_ld_u32(ent + 0x34)) + 0xC, rf(r4) * 0.75f / k32768 + 0.25f);
        }
        if (type >= 6) {
            f32 c0 = pp_ld_f32(0x80123994u);
            x = pp_ld_f32(rec + 8); y = pp_ld_f32(rec + 0xC); z = pp_ld_f32(rec + 0x10);
            x = pp_ld_f32(vec + 4) * pp_ld_f32(rec + 0x38) + x;
            y = pp_ld_f32(vec + 4) * pp_ld_f32(rec + 0x3C) + y;
            z = pp_ld_f32(vec + 4) * pp_ld_f32(rec + 0x40) + z;
            x = pp_ld_f32(vec + 8) * pp_ld_f32(rec + 0x44) + x;
            y = pp_ld_f32(vec + 8) * pp_ld_f32(rec + 0x48) + y;
            z = pp_ld_f32(vec + 8) * pp_ld_f32(rec + 0x4C) + z;
            x = pp_ld_f32(rec + 0x44) * c0 + x;
            y = pp_ld_f32(rec + 0x48) * c0 + y;
            z = pp_ld_f32(rec + 0x4C) * c0 + z;
            f32 c1 = pp_ld_f32(type == 6 ? 0x80123998u : 0x8012399Cu);
            x = pp_ld_f32(vec) * pp_ld_f32(rec + 0x2C) + x;
            y = pp_ld_f32(vec) * pp_ld_f32(rec + 0x30) + y;
            z = pp_ld_f32(vec) * pp_ld_f32(rec + 0x34) + z;
            x = pp_ld_f32(rec + 0x2C) * c1 + x;
            y = pp_ld_f32(rec + 0x30) * c1 + y;
            z = pp_ld_f32(rec + 0x34) * c1 + z;
            x = pp_ld_f32(rec + 0x38) * half + x;
            y = pp_ld_f32(rec + 0x3C) * half + y;
            z = pp_ld_f32(rec + 0x40) * half + z;
            f32 px = pp_ld_f32(sp + 0x29C);
            if (pp_ld_s16(sp + 0x296) != 0) {
                u32 a = G_CARFLAGS + (u32)slot * 4u, w = pp_ld_u32(a);
                u32 tr = 0x8013C098u + (u32)slot * 24u;
                if (type == 6 || type == 7) {
                    u32 bit = type == 6 ? 0x4000u : 0x8000u, o = type == 6 ? 0 : 0xCu;
                    if (!(w & bit)) pp_st_u32(a, w | bit);
                    else {
                        pp_st_f32(sp + 0x29C, pp_ld_f32(tr + o)); pp_st_f32(sp + 0x2A0, pp_ld_f32(tr + o + 4));
                        pp_st_f32(sp + 0x2A4, pp_ld_f32(tr + o + 8));
                    }
                    pp_st_f32(tr + o, x); pp_st_f32(tr + o + 4, y); pp_st_f32(tr + o + 8, z);
                }
            } else {
                pp_st_f32(sp + 0x2B8, px - x);
                pp_st_f32(sp + 0x2BC, pp_ld_f32(sp + 0x2A0) - y);
                pp_st_f32(sp + 0x2C0, pp_ld_f32(sp + 0x2A4) - z);
                pp_st_f32(sp + 0x2C4, x); pp_st_f32(sp + 0x2C8, y); pp_st_f32(sp + 0x2CC, z);
                f32 len = pp_call_f(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(sp + 0x2B8));
                x = pp_ld_f32(sp + 0x2C4); y = pp_ld_f32(sp + 0x2C8); z = pp_ld_f32(sp + 0x2CC);
                if (!(len == 0.0f)) {
                    f32 f2 = rf((u32)i) * (len / rf((u32)count));
                    x = pp_ld_f32(sp + 0x2B8) * f2 + x;
                    y = pp_ld_f32(sp + 0x2BC) * f2 + y;
                    z = pp_ld_f32(sp + 0x2C0) * f2 + z;
                }
            }
            f32 r = rf(rng()) * pp_ld_f32(0x801239A0u);
            pp_st_f32(model_rec(pp_ld_u32(ent + 0x34)) + 0xC, r / k32768 + pp_ld_f32(0x801239A4u));
        }
        pp_st_f32(sp + 0x2C4, x); pp_st_f32(sp + 0x2C8, y); pp_st_f32(sp + 0x2CC, z);
        pp_st_s16(sp + 0x296, 0);
        pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai(pp_ld_u32(ent + 0x34)), pp_ai(0), pp_ai(0xF));
        s32 mk = pp_ld_s8(rec + 0x35C);
        if (mk >= 0) {
            s32 st = pp_ld_s8(rec + 0x35D);
            if (st == 0 || st == 1)
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai(pp_ld_u32(ent + 0x34)), pp_ai(0), pp_ai(1u << (mk & 31)));
        }
        if (type >= 6) {
            s32 c = pp_ld_s8(0x80111299u + (u32)slot * 13u + pp_ld_u8(car + 8));
            u32 cw = c == 0 ? col[1] : c == 1 ? col[2] : col[3];       /* sp+0x270 / 0x26C / 0x268 */
            if (c == 0 || c == 1 || c == 2) pp_st_u32(model_rec((u32)(s32)pp_ld_s16(ent + 0x36)) + 0x3C, cw);
        } else if (type == 4) {
            u32 fa = 0x8013A020u + (u32)slot;
            u8 b = pp_ld_u8(fa);
            pp_st_u8(model_rec(pp_ld_u32(ent + 0x34)) + 0x3C, b);
            pp_st_u8(model_rec(pp_ld_u32(ent + 0x34)) + 0x3D, b);
            pp_st_u8(model_rec(pp_ld_u32(ent + 0x34)) + 0x3E, b);
            pp_st_u8(model_rec(pp_ld_u32(ent + 0x34)) + 0x3F, 0xFF);
            u8 nb = (u8)(b - 3);
            pp_st_u8(fa, nb < 0x35 ? 0x35 : nb);
        } else if (type == 5) {
            pp_st_u32(model_rec((u32)(s32)pp_ld_s16(ent + 0x36)) + 0x3C, col[0]);   /* sp+0x274 */
        } else {
            pp_st_u32(model_rec((u32)(s32)pp_ld_s16(ent + 0x36)) + 0x3C, sub == 1 ? col[5] : col[4]);   /* sp+0x260 / 0x264 */
        }
        pp_st_f32(ent + 0x28, x); pp_st_f32(ent + 0x2C, y); pp_st_f32(ent + 0x30, z);
    }
}
