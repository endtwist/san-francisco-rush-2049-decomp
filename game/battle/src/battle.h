/* battle.h — battle mode / runtime image B ("ovl2": race HUD, stunts, battle
 * weapons) decomp. Image B: ROM 0xB6FEC4 (raw deflate) -> 0x8038A400,
 * text 0x8038A400-0x80393B34, data -0x80394F70, BSS -0x8039B440.
 *
 * All state lives in the RDRAM mirror (bx_mem.h). Layout facts below are the
 * ROM's own offsets as used by the decompiled code; each was read from the
 * disassembly and is exercised by the differential tests in test/.
 * Field names are descriptive (no original source exists for image B).
 */
#ifndef BATTLE_H
#define BATTLE_H
#include "bx_mem.h"

/* ---- player records (0x3B8 bytes) ---- */
#define PLAYER_ARRAY      0x80152818u
#define PLAYER_SIZE       0x3B8u
#define PLAYER_COUNT_S16  0x801543CAu   /* s16 active player-record count */
#define PL_POS            0x008u        /* f32[3] */
#define PL_MTX            0x02Cu        /* f32[3][3] orientation */
#define PL_ACTIVE         0x308u        /* s8 */
#define PL_EXCLUDED       0x359u        /* s8 */
#define PL_CAR            0x35Bu        /* s8 car index */
#define PL_INPUT          0x380u        /* u32 -> input/config block */
#define PL_WEAPON         0x384u        /* s8 held weapon kind, 8 = none */
#define PL_AMMO           0x385u        /* s8 ammo, -1 = none */
#define PL_HEALTH         0x386u        /* s16, 800 = full (0x8010D4D0 refill) */
#define PL_LAST_HIT       0x388u        /* s16 last damage amount */
#define PL_FLAGS          0x38Cu        /* u32 status bits (4 = armour: dmg*0.2) */
#define PL_3A0            0x3A0u
#define PL_3A2            0x3A2u
#define PL_3A3            0x3A3u
#define PL_3A4            0x3A4u

/* ---- car records (0x808 bytes, gamecore/physics car_physics.h) ---- */
#define CAR_ARRAY         0x8014A250u
#define CAR_SIZE          0x808u
#define CAR_DEAD          0x640u        /* s8: nonzero = no further damage */
#define CAR_TEAM_TABLE    0x8012E67Cu   /* s8 per car index */

/* ---- weapon projectile records (0x68 bytes, pool 0x8039A520) ---- */
#define WREC_POOL         0x8039A520u
#define WREC_ACTIVE_HEAD  0x8039A530u
#define WR_KIND           0x06u         /* u8/s8 weapon kind 0..8 */
#define WR_OBJ_A          0x60u         /* u32 -> 60-byte scene object */
#define WR_OBJ_B          0x64u

/* ---- scene-object pool used by weapon effects ---- */
#define FXOBJ_POOL        0x80394F70u
#define FX_RES_TABLE      0x80399B18u   /* u32[] resource handles */

static inline u32 player_addr(s32 i) { return PLAYER_ARRAY + (u32)i * PLAYER_SIZE; }
static inline u32 car_addr(s32 i)    { return CAR_ARRAY + (u32)i * CAR_SIZE; }

/* ---- decompiled functions (ROM address in the name) ---- */
void b_8038A400(void);
void b_8038CB10(void);
void b_8038CB18(void);
void b_8038F560(void);
void b_8038FCD8(void);
void b_80390B00(void);
void b_80390B08(void);
void b_80391640(void);
void b_80391648(void);
void b_803925C8(void);

void b_8038CA24_player_battle_reset(s32 player);
void b_8038D1A8_init_fx_pools(void);
u32  b_8038D328_fx_create(s32 res_index, u32 parent, u32 flags, s32 no_transform);
void b_8038D3A4_apply_damage(u32 source, u32 target, s32 amount);
void b_8038D798_radial_damage(u32 origin, u32 endpoint, s32 source_player,
                              f32 radius_sq, s32 magnitude);
void b_8038E088_wrec_release_fx(u32 rec);
void b_80391490_counter_inc(void);
void b_803914A8_counter_clear(void);
void b_803914B4_hit_event(s32 a, s32 b, s32 c);

u32  b_8038D054_spawn_particle(s32 type, u32 pos, u32 unused);
void b_8038D200_place_object(u32 rec, s32 mode);
void b_8038D498_sonic_ring(u32 rec);
u32  b_8038DA78_sweep_hit(u32 rec, u32 prev);
void b_8038DDDC_homing_steer(u32 rec);
void b_8038F568_auto_aim(u32 pl);
void b_8038F938_status_fx(u32 pl, u32 car, s32 car_index);
void b_8038E114_weapons_update(void);
void b_8038FCE0_battle_frame(void);
void b_8038CB20(void);
void b_8038A8CC_scorch_reset(void);
void b_8038A95C_hud_release(s32 player);
void b_8038AA14_lock_release(s32 player);
void b_8038C910_hud_attach(s32 player);
void b_803908D0_battle_init(void);
void b_8039244C_hud_teardown(void);
void b_8010D3C0_pickup(u32 obj);
void b_8010C7F4_mine_trigger(u32 obj);
void b_80390D38_health_respawn(void);
void b_80390B10_shield_respawn(void);
void b_80390F60_pickups_frame(void);
void b_8039133C_pickup_setup(s32 keep_array);
s32  b_80393518_ammo_hud(u32 unused);
void b_803925D0_hud_setup(void);
s32  b_803936A8_scoreboard_hud(u32 unused);
/* docs/068 (battle_hud2.c, battle_hud3.c, battle_main2.c). `sp` = the ROM
 * function's own frame address (stack-resident locals / carried words). */
s32  b_80392FE4_healthbar(u32 obj);
s32  b_80391650_status_icons(u32 sp);
s32  b_80391864_weapon_icons(u32 sp);
void b_80391B00_battle_icons(u32 sp);
void b_8038A408_scorch_place(u32 pos, s32 car, u32 sp);
s32  b_80392894_stunt_hud(u32 a0, u32 sp);
void b_8010C974_bomb(u32 ent, s32 ev, u32 sp);
void b_8038AA8C_player_hud(u32 rec, s32 alive, u32 sp);
/* main-image battle rules (battle_rules.c) */
void m_800F7E30_score_add(s32 a, s32 b, s32 c);
void m_800F7E70_score_reset(void);
void m_800C55E4_kill_credit(s32 a, s32 b, s32 c);
#endif
