/*
 * battle_core — image B battle core: damage, player reset, effect objects, hit-event ring.
 *
 * b_8038CA24_player_battle_reset resets one player's battle state (weapon none, ammo -1,
 * status flags cleared) and its HUD and lock-on slots. init_fx_pools sets up two image-B
 * pools; fx_create takes a 60-byte node from the effect pool and creates its scene object.
 * apply_damage subtracts damage from the target's health (s16 at +0x386), ignoring dead
 * targets, the same car and the same team; armour scales it by 0.2; on depletion it gives kill
 * credit (0x800C55E4) and marks the car dead. radial_damage hurts every live player inside
 * a radius by ((r2-d2)/r2)^2 * magnitude, times 0.35 for a shielded target hit from the
 * front. wrec_release_fx releases a weapon record's effect objects by kind. counter_inc
 * and counter_clear step and clear a byte counter at 0x80399AE0. hit_event pushes a
 * 24-byte entry (a, b, c and four screen coordinates) into a 4-slot ring at 0x80395E70
 * after adding c to the score matrix. scorch_reset empties the scorch-mark ring.
 * hud_release and lock_release free a player's HUD and lock-on slots; hud_attach installs
 * a player's HUD draw callback and object. battle_init sets up the projectile, decal,
 * effect and casing pools and the resource and sprite handles. hud_teardown stops the
 * loop sound and releases every viewport's HUD slots.
 *
 * ROM: 0x8038A400 (8 bytes)  b_8038A400 (empty function)
 * ROM: 0x8038CA24 (236 bytes)  b_8038CA24_player_battle_reset
 * ROM: 0x8038D1A8 (88 bytes)  b_8038D1A8_init_fx_pools
 * ROM: 0x8038D328 (124 bytes)  b_8038D328_fx_create
 * ROM: 0x8038D3A4 (244 bytes)  b_8038D3A4_apply_damage
 * ROM: 0x8038D798 (736 bytes)  b_8038D798_radial_damage
 * ROM: 0x8038E088 (140 bytes)  b_8038E088_wrec_release_fx
 * ROM: 0x80391490 (24 bytes)  b_80391490_counter_inc
 * ROM: 0x803914A8 (12 bytes)  b_803914A8_counter_clear
 * ROM: 0x803914B4 (396 bytes)  b_803914B4_hit_event
 * ROM: 0x8038A8CC (144 bytes)  b_8038A8CC_scorch_reset
 * ROM: 0x8038A95C (184 bytes)  b_8038A95C_hud_release
 * ROM: 0x8038AA14 (120 bytes)  b_8038AA14_lock_release
 * ROM: 0x8038C910 (276 bytes)  b_8038C910_hud_attach
 * ROM: 0x803908D0 (560 bytes)  b_803908D0_battle_init
 * ROM: 0x8039244C (380 bytes)  b_8039244C_hud_teardown
 */
#include "battle.h"
#include "bx_ext.h"

/* ------------------------------------------------------------------------
 * Empty functions: `jr ra; nop` (03E00008 00000000) in the ROM image.
 * Validation: test case EMPTY_* checks the two words in ovl2_image.bin.
 * ------------------------------------------------------------------------ */
void b_8038A400(void) {}

/* ------------------------------------------------------------------------
 * 0x8038CA24, 236 B, hand. Reset one player's battle state (weapon none,
 * ammo -1, status flags cleared) and its HUD/lock-on slots. Game callers:
 * 0x800C554C, 0x800D34BC, 0x800FBA8C (a0 = s16 player index).
 * Validation: case CA24_*.
 * ------------------------------------------------------------------------ */
void b_8038CA24_player_battle_reset(s32 player)
{
    s32 p = (s16)player;
    u32 pl = player_addr(p);
    u32 hud = 0x80399550u + (u32)p * 328u;
    u32 lock = 0x80399120u + (u32)p * 268u;

    WU32(pl + PL_FLAGS, 0);
    WU8(pl + PL_3A2, 0);
    WU8(pl + PL_3A0, 0);
    WU32(pl + PL_3A4, 0);
    WU8(pl + PL_WEAPON, 8);
    WU8(pl + PL_AMMO, 0xFF);
    WU8(0x80399118u + (u32)p, 9);
    WU32(hud + 0x104, 0xFFFFFFFFu);
    WU8(hud + 0x138, 0xFF);
    WF32(hud + 0x144, 0.0f);
    WF32(lock + 0x108, 0.0f);
    WU32(lock + 0x00, 0xFFFFFFFFu);
    WU32(lock + 0x04, 0xFFFFFFFFu);
    WU32(lock + 0x08, 0xFFFFFFFFu);
    WU32(lock + 0x0C, 0xFFFFFFFFu);
    WU32(lock + 0x10, 0xFFFFFFFFu);
}

/* ------------------------------------------------------------------------
 * 0x8038D1A8, 88 B, hand (also byte-matched upstream: cloud/matches/ovl_b).
 * Initialise two pools in image-B BSS via 0x800B0550.
 * Validation: case D1A8_direct.
 * ------------------------------------------------------------------------ */
void b_8038D1A8_init_fx_pools(void)
{
    ext_800B0550(0x80395EE8u, 0x80395F00u, 0x40, 0x32, 0);
    ext_800B0550(0x80396B80u, 0x80396B98u, 0x1C, 0x96, 0);
}

/* ------------------------------------------------------------------------
 * 0x8038D328, 124 B, hand. PRIVATE (IPA) convention: s1 = resource index,
 * s2 = a2 pass-through, s3 = a3 pass-through, s4 = "no transform" flag;
 * returns node in v0 (also left in s0). Allocates a 60-byte node from the
 * effect pool (no null check in the ROM) and creates its scene object.
 * Validation: case D328_* (captured from 0x8038E114 call sites).
 * ------------------------------------------------------------------------ */
u32 b_8038D328_fx_create(s32 res_index, u32 a2, u32 a3, s32 no_transform)
{
    u32 node = ext_8008E3C0_pool_alloc(FXOBJ_POOL);
    u32 res = BU32(FX_RES_TABLE + (u32)res_index * 4u);
    u32 obj;
    if (no_transform != 0)
        obj = ext_8008E398(res, 0, a2, a3);
    else
        obj = ext_8008E398(res, node + 8, a2, a3);
    WU32(node + 4, obj);
    return node;
}

/* ------------------------------------------------------------------------
 * 0x8038D3A4, 244 B, hand. Apply `amount` damage from player record
 * `source` to player record `target` (health s16 @ +0x386). Ignored if the
 * target's car is dead, same car, or same team. Armour flag (+0x38C & 4)
 * scales by binary32 0.2f then truncates. Wraps through s16 BEFORE the <= 0
 * test (cf. cloud/work/small_overlay_service_pair). On depletion: health 0,
 * kill credit 0x800C55E4(src car, dst car, 1), car marked dead.
 * Validation: case D3A4_* (+ indirectly every D798 case).
 * ------------------------------------------------------------------------ */
void b_8038D3A4_apply_damage(u32 source, u32 target, s32 amount)
{
    s32 tcar = BS8(target + PL_CAR);
    s32 scar;
    s32 old;

    if (BS8(car_addr(tcar) + CAR_DEAD) != 0) return;
    scar = BS8(source + PL_CAR);
    if (scar == tcar) return;
    if (BS8(CAR_TEAM_TABLE + (u32)tcar) == BS8(CAR_TEAM_TABLE + (u32)scar)) return;
    if (BU32(target + PL_FLAGS) & 4u)
        amount = trunc_w((f32)amount * FC(0x3E4CCCCD));
    old = BS16(target + PL_HEALTH);
    WU16(target + PL_LAST_HIT, (u32)amount);
    WU16(target + PL_HEALTH, (u32)(old - amount));
    if (BS16(target + PL_HEALTH) > 0) return;
    WU16(target + PL_HEALTH, 0);
    ext_800C55E4(BS8(source + PL_CAR), BS8(target + PL_CAR), 1);
    WU8(car_addr(BS8(target + PL_CAR)) + CAR_DEAD, 1);
}

/* ------------------------------------------------------------------------
 * 0x8038D798, 736 B, hand. Radial (explosion) damage around `origin`:
 * every live player inside radius_sq gets ((r2-d2)/r2)^2 * magnitude, times
 * 0.35f when the target is kind-5 shielded and the blast direction (endpoint-
 * origin in the target's frame, 0x800A61B0 + angle 0x8008C768) is within
 * |angle| < 1.35f. Count @0x801543CA re-read every iteration.
 * Callers: 0x8010D2C4 (main), 5 sites in 0x8038E114.
 * Validation: case D798_*.
 * ------------------------------------------------------------------------ */
void b_8038D798_radial_damage(u32 origin, u32 endpoint, s32 source_player,
                              f32 radius_sq, s32 magnitude)
{
    u32 t = PLAYER_ARRAY;
    if (!(PLAYER_ARRAY + (u32)BS16(PLAYER_COUNT_S16) * PLAYER_SIZE >= PLAYER_ARRAY + 1))
        return;
    do {
        if (BS8(car_addr(BS8(t + PL_CAR)) + CAR_DEAD) == 0 &&
            BS8(t + PL_ACTIVE) != 0 && BS8(t + PL_EXCLUDED) == 0) {
            f32 dx = BF32(origin + 0) - BF32(t + PL_POS + 0);
            f32 dy = BF32(origin + 4) - BF32(t + PL_POS + 4);
            f32 dz = BF32(origin + 8) - BF32(t + PL_POS + 8);
            f32 d2 = dz * dz + (dx * dx + dy * dy);
            if (d2 < radius_sq) {
                f32 w = (radius_sq - d2) / radius_sq;
                f32 mag = (f32)magnitude;
                u32 src = player_addr(source_player);
                if (BS8(t + PL_WEAPON) == 5) {
                    u32 dir = bx_scratch_alloc(12), out = bx_scratch_alloc(12);
                    f32 ang;
                    WF32(dir + 0, BF32(endpoint + 0) - BF32(origin + 0));
                    WF32(dir + 4, BF32(endpoint + 4) - BF32(origin + 4));
                    WF32(dir + 8, BF32(endpoint + 8) - BF32(origin + 8));
                    ext_800A61B0(dir, out, t + PL_MTX);
                    ang = ext_8008C768(BF32(out + 0), BF32(out + 8));
                    if (ang < 0.0f) ang = -ang;
                    if (ang < FC(0x3FACCCCD))
                        b_8038D3A4_apply_damage(src, t, trunc_w(w * w * mag * FC(0x3EB33333)));
                    else
                        b_8038D3A4_apply_damage(src, t, trunc_w(w * w * mag));
                } else {
                    b_8038D3A4_apply_damage(src, t, trunc_w(w * w * mag));
                }
            }
        }
        t += PLAYER_SIZE;
    } while (t < PLAYER_ARRAY + (u32)BS16(PLAYER_COUNT_S16) * PLAYER_SIZE);
}

/* ------------------------------------------------------------------------
 * 0x8038E088, 140 B, hand. PRIVATE: s1 = weapon record. Release the
 * record's effect objects by kind (jump table 0x80394DF4): kind 3 releases
 * +0x64 then +0x60; kind 5 none; kinds 0-2,4,6-8 release +0x60. Release =
 * 0x80090254((s16)obj->handle@+4) then pool_free(0x80394F70, obj).
 * Validation: case E088_*.
 * ------------------------------------------------------------------------ */
static void fx_release(u32 obj)
{
    ext_80090254((s16)BU32(obj + 4));
    ext_800AFA84_pool_free(FXOBJ_POOL, obj);
}

void b_8038E088_wrec_release_fx(u32 rec)
{
    u32 kind = BU8(rec + WR_KIND);
    if (kind >= 9) return;
    if (kind == 5) return;
    if (kind == 3) fx_release(BU32(rec + WR_OBJ_B));
    fx_release(BU32(rec + WR_OBJ_A));
}

/* 0x80391490, 24 B, hand: (s8)D_80399AE0 += 1. Caller 0x8010D640.
 * Validation: case 91490_direct. */
void b_80391490_counter_inc(void) { WU8(0x80399AE0u, (u32)(BS8(0x80399AE0u) + 1)); }

/* 0x803914A8, 12 B, hand: D_80399AE0 = 0. Caller 0x800BB940.
 * Validation: case 914A8_direct. */
void b_803914A8_counter_clear(void) { WU8(0x80399AE0u, 0); }

/* ------------------------------------------------------------------------
 * 0x803914B4, 396 B, hand. Hit/score event: (s8 a, s8 b, s8 c). c < 0 first
 * adds c to the score matrix (0x800F7E30(a, b, c)) and, when D_80146130 is set, only proceeds while
 * player[a]+0x3A3 > 0 (else clears it). Then pushes a 24-byte entry into the
 * 4-slot ring @0x80395E70 (index s8 @0x80395ED0) holding a, b, c and four
 * screen coordinates converted from the s32 tables @0x80115F28 (by b) and
 * @0x803940D0 (by a), row = s16 D_80151AD0 (32-byte rows).
 * Callers: 0x800C562C, 0x800C60B8, 0x800C6FAC, 0x800E0FF8/1084/1120.
 * Validation: case 914B4_*.
 * ------------------------------------------------------------------------ */
void b_803914B4_hit_event(s32 a0, s32 a1, s32 a2)
{
    s32 a = (s8)a0, b = (s8)a1, c = (s8)a2;
    s32 idx, row;
    u32 e, tb, ta;

    if (c < 0) {
        ext_800F7E30(a, b, c);   /* adds c (< 0) to score[a][b] */
        if (BS8(0x80146130u) == 0) return;
        if (BS8(player_addr(a) + PL_3A3) <= 0) {
            WU8(player_addr(a) + PL_3A3, 0);
            return;
        }
    }
    idx = BS8(0x80395ED0u);
    WU8(0x80395ED0u, (u32)(idx + 1));
    if (BS8(0x80395ED0u) >= 4) WU8(0x80395ED0u, 0);
    e = 0x80395E70u + (u32)idx * 24u;
    WU8(e + 0, 1);
    WU8(e + 1, 0);
    WU8(e + 3, (u32)a);
    WU8(e + 2, (u32)b);
    WU8(e + 0x14, (u32)c);
    row = BS16(0x80151AD0u);
    tb = 0x80115F28u + (u32)(row * 32) + (u32)(b * 8);
    ta = 0x803940D0u + (u32)(row * 32) + (u32)(a * 8);
    WF32(e + 0x04, (f32)BS32(tb - 0x20));
    WF32(e + 0x08, (f32)BS32(tb - 0x1C));
    WF32(e + 0x0C, (f32)BS32(ta - 0x20));
    WF32(e + 0x10, (f32)BS32(ta - 0x1C));
}

/* ------------------------------------------------------------------------
 * 0x8038A8CC, 144 B, hand. Reset the scorch-mark ring: clear 0x80399A70
 * (u8) / 0x80399A72 (u16), register "SCORCH_MARK" with 0x800B24EC
 * (a1 = 0x80399AD8, a3 = (s8)(D_80140BDC - 1), sp10 = 1), then zero
 * 0x80399A74..0x80399AD7. Game caller 0x800BC1CC. Validation: case A8CC_*.
 * ------------------------------------------------------------------------ */
void b_8038A8CC_scorch_reset(void)
{
    u32 a;
    WU8(0x80399A70u, 0);
    WU16(0x80399A72u, 0);
    ext_800B24EC(0x80394D14u /* "SCORCH_MARK" */, 0x80399AD8u, 0, (s8)(BU8(0x80140BDCu) - 1), 1);
    for (a = 0x80399A74u; a < 0x80399AD8u; a += 4) WU32(a, 0);
}

/* 0x8038A95C, 184 B, hand. PRIVATE: s4 = player (s16). Release the five
 * HUD object handles at 0x80399550 + 328*p (+0..+0x10) and the one at
 * +0x104 (then +0x139 = -1). Release = 0x80090254((s16)h), slot = -1.
 * Validation: case A95C_*. */
static void release_slot(u32 a)
{
    u32 v = BU32(a);
    if (v != 0xFFFFFFFFu) { ext_80090254((s16)v); WU32(a, 0xFFFFFFFFu); }
}

void b_8038A95C_hud_release(s32 player)
{
    s32 p = (s16)player;
    u32 hud = 0x80399550u + (u32)p * 328u;
    int k;
    u32 v;
    for (k = 0; k < 5; k++) release_slot(hud + 4u * (u32)k);
    v = BU32(hud + 0x104);
    if (v != 0xFFFFFFFFu) {
        ext_80090254((s16)v);
        WU32(hud + 0x104, 0xFFFFFFFFu);
        WU8(hud + 0x139, 0xFF);
    }
}

/* 0x8038AA14, 120 B, hand. a0 = player (s16): release the five lock-on
 * handles at 0x80399120 + 268*p. Validation: case AA14_*. */
void b_8038AA14_lock_release(s32 player)
{
    s32 p = (s16)player;
    u32 lock = 0x80399120u + (u32)p * 268u;
    int k;
    for (k = 0; k < 5; k++) release_slot(lock + 4u * (u32)k);
}

/* ------------------------------------------------------------------------
 * 0x8038C910, 276 B, hand. a0 = player (s16). If the player's HUD slot is
 * unused (s16 +0x2F6 < 0): install the HUD draw callback 0x8038AA8C at
 * +0x304, player id at +0x2F8, time 0x8002EB90 at +0x300, allocate its HUD
 * object with 0x800AF5E0 (BU16 0x80142972, 0xF, 0x80139320[p*16], 0x2000,
 * p, -1, 1) into 0x80139338[p*16] and +0x2F6, and offset it by the weapon-1
 * mount 0x803943A4 + 12*model + 0x9C (0x8008D6FC). Game caller 0x800B0D1C.
 * Validation: case C910_*.
 * ------------------------------------------------------------------------ */
void b_8038C910_hud_attach(s32 player)
{
    s32 p = (s16)player;
    u32 pl = player_addr(p), v1 = pl + 0x2F0, t1;
    u32 h;
    if (BS16(pl + 0x2F6) >= 0) return;
    WU16(v1 + 4, 0);
    WU32(v1 + 0x14, 0x8038AA8Cu);
    WU16(v1 + 8, (u32)p);
    WF32(v1 + 0x10, BF32(0x8002EB90u));
    t1 = 0x80139320u + (u32)p * 64u;
    h = ext_800AF5E0(BU16(0x80142972u), 0xF, BU32(t1), 0x2000, (u32)p, 0xFFFFFFFFu, 1);
    WU32(t1 + 0x18, h);
    WU16(v1 + 6, h);
    ext_8008D6FC(BS16(v1 + 6), 0x803943A4u + BU8(car_addr(p) + 8) * 12u + 0x9C, 0);
}

/* ------------------------------------------------------------------------
 * 0x803908D0, 560 B, hand. Battle/HUD module init (game caller 0x800FBB18):
 * pools — projectiles 0x8039A520 (24 x 0x68 @0x80399B60), decals 0x8039A5F8
 * (24 x 8 @0x8039A538), effect objects 0x80394F70 (24 x 0x3C @0x8039AE98),
 * casings 0x8039AE80 (30 x 0x48 @0x8039A610) via 0x800B0550; resource handles
 * 0x80399B18[10] / 0x80399B40[7] from the name tables 0x803942EC / 0x80394314
 * (0x80092E2C, bank (s8)(D_80140BDC-1)); sprite ids 0x80399AF8[5] /
 * 0x80399B08[5] from 0x80394330 / 0x80394344 (0x800B24EC); the four shield
 * bubble handles 0x80394F90 + 52*i = -1; then 0x8038D1A8.
 * Validation: case 908D0_*.
 * ------------------------------------------------------------------------ */
void b_803908D0_battle_init(void)
{
    u32 s0, s1;
    WU16(0x80394F88u, 0);
    ext_800B0550(WREC_POOL, 0x80399B60u, 0x68, 0x18, 0);
    ext_800B0550(0x8039A5F8u, 0x8039A538u, 8, 0x18, 0);
    ext_800B0550(FXOBJ_POOL, 0x8039AE98u, 0x3C, 0x18, 0);
    ext_800B0550(0x8039AE80u, 0x8039A610u, 0x48, 0x1E, 0);
    for (s0 = 0x80399B18u, s1 = 0x803942ECu; s0 < 0x80399B40u; s0 += 4, s1 += 4)
        WU32(s0, ext_80092E2C(BU32(s1), 0, (s8)(BU8(0x80140BDCu) - 1), 0));
    for (s0 = 0x80399B40u, s1 = 0x80394314u; s0 < 0x80399B5Cu; s0 += 4, s1 += 4)
        WU32(s0, ext_80092E2C(BU32(s1), 0, (s8)(BU8(0x80140BDCu) - 1), 0));
    for (s0 = 0x80399AF8u, s1 = 0x80394330u; s0 < 0x80399B02u; s0 += 2, s1 += 4)
        ext_800B24EC(BU32(s1), s0, 0, (s8)(BU8(0x80140BDCu) - 1), 1);
    for (s0 = 0x80399B08u, s1 = 0x80394344u; s0 < 0x80399B12u; s0 += 2, s1 += 4)
        ext_800B24EC(BU32(s1), s0, 0, (s8)(BU8(0x80140BDCu) - 1), 1);
    WU32(0x80394F90u, 0xFFFFFFFFu);
    WU32(0x80394FC4u, 0xFFFFFFFFu);
    WU32(0x80394FF8u, 0xFFFFFFFFu);
    WU32(0x8039502Cu, 0xFFFFFFFFu);
    b_8038D1A8_init_fx_pools();
}

/* ------------------------------------------------------------------------
 * 0x8039244C, 380 B, hand. HUD teardown (game caller 0x800D59DC): stop the
 * loop sound 0x80395ED4, then for each of s16 D_80151AD0 viewports release
 * the handles of its three 0x34-stride slots (0x80395C00 +2 -> kind 8,
 * 0x80395CD0 +2 -> 0, 0x80395DA0 +0) and its ten 0x48-stride slots at
 * 0x803950C0 + 0x2D0*v (+2, kind := 11). Validation: case 9244C_*.
 * ------------------------------------------------------------------------ */
static void release16(u32 a)
{
    s32 h = BS16(a);
    if (h != -1) { ext_80090254(h); WU16(a, 0xFFFF); }
}

void b_8039244C_hud_teardown(void)
{
    u32 s5 = 0x80395C00u, s6 = 0x80395CD0u, s7 = 0x80395DA0u, fp = 0x803950C0u;
    if (BU32(0x80395ED4u) != 0) {
        ext_800B358C(BU32(0x80395ED4u));
        WU32(0x80395ED4u, 0);
    }
    if (BS16(0x80151AD0u) <= 0) return;
    do {
        int k;
        u32 s0;
        release16(s5 + 2);
        WU16(s5, 8);
        release16(s6 + 2);
        WU16(s6, 0);
        release16(s7);
        for (k = 0, s0 = fp; k != 10; k++, s0 += 0x48) {
            release16(s0 + 2);
            WU16(s0, 11);
        }
        fp += 0x2D0; s5 += 0x34; s6 += 0x34; s7 += 0x34;
    } while (fp < 0x803950C0u + (u32)(BS16(0x80151AD0u) * 720));
}
