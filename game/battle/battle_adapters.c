/*
 * battle_adapters — registry entries for the battle and image-B (overlay 2) functions.
 *
 * Registers the battle ports (game/battle/src) with the port registry so that the callers outside the overlay (the main image's race code, the HUD scripts and the object
 * handler tables, which name them by ROM address) reach them; hand_battle_register returns the NULL-terminated PPPortInfo table, and the runtime's hand-port discovery
 * picks it up. The thunks only turn the N64 words of those callers into the typed arguments of the functions. Image-B functions whose inputs are callee-saved
 * registers (s1..s5) are only called from inside the overlay and are not registered.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_level_obj.h"
#include "src/battle.h"
#include "src/battle_core.c"
#include "src/battle_hud.c"
#include "src/battle_hud2.c"
#include "src/battle_hud3.c"
#include "src/battle_main.c"
#include "src/battle_main2.c"
#include "src/battle_update.c"
#include "src/battle_weapons.c"
#include "src/battle_rules.c"

#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define AI(k) (a[k].v.i)

/* ---- no-argument void functions ---------------------------------------- */
#define VOID0(fn) static PPRet hb_##fn(const PPArg *a) { RET0; (void)a; fn(); return r; }
static void battle_nop(void) {}   /* 0x8038A400: `jr ra; nop` */
VOID0(battle_nop)
VOID0(battle_fx_pools_init) VOID0(battle_counter_inc) VOID0(battle_counter_clear)
VOID0(battle_weapons_update) VOID0(battle_frame) VOID0(battle_smoke_trails)
VOID0(battle_scorch_reset) VOID0(battle_init) VOID0(battle_hud_teardown)
VOID0(battle_health_respawn) VOID0(battle_shield_respawn) VOID0(battle_pickups_frame)
VOID0(battle_hud_setup) VOID0(battle_icons)

/* ---- argument functions ------------------------------------------------- */
static PPRet hb_radial_damage(const PPArg *a)
{
    RET0;
    battle_radial_damage((const f32 *)nat_ptr(AI(0)), (const f32 *)nat_ptr(AI(1)), (s32)AI(2), a[3].v.f, (s32)AI(4));
    return r;
}
static PPRet hb_hit_event(const PPArg *a) { RET0; battle_hit_event((s32)AI(0), (s32)AI(1), (s32)AI(2)); return r; }
static PPRet hb_spawn_particle(const PPArg *a)
{
    RET0;
    Particle *p = battle_spawn_particle((s32)AI(0), (const f32 *)nat_ptr(AI(1)));

    r.i = p != NULL ? nat_map_n64(p) : 0u;
    return r;
}
static PPRet hb_homing_steer(const PPArg *a) { RET0; battle_homing_steer((WeaponRec *)nat_ptr(AI(0))); return r; }
static PPRet hb_auto_aim(const PPArg *a) { RET0; battle_auto_aim((CarData *)nat_ptr(AI(0))); return r; }
static PPRet hb_lock_release(const PPArg *a) { RET0; battle_lock_release((s32)AI(0)); return r; }
static PPRet hb_pickup(const PPArg *a) { RET0; battle_pickup_handler(level_object_at(AI(0))); return r; }
static PPRet hb_mine_trigger(const PPArg *a) { RET0; battle_mine_trigger(level_object_at(AI(0))); return r; }
static PPRet hb_pickup_setup(const PPArg *a) { RET0; battle_pickup_setup((s32)AI(0)); return r; }
static PPRet hb_ammo_hud(const PPArg *a) { RET0; (void)a; r.i = (u32)battle_ammo_hud(); return r; }
static PPRet hb_scoreboard_hud(const PPArg *a) { RET0; (void)a; r.i = (u32)battle_scoreboard_hud(); return r; }
static PPRet hb_healthbar(const PPArg *a) { RET0; r.i = (u32)battle_healthbar((Blit *)nat_ptr(AI(0))); return r; }
static PPRet hb_status_icons(const PPArg *a) { RET0; (void)a; r.i = (u32)battle_status_icons(); return r; }
static PPRet hb_weapon_icons(const PPArg *a) { RET0; (void)a; r.i = (u32)battle_weapon_icons(); return r; }
static PPRet hb_stunt_hud(const PPArg *a) { RET0; (void)a; r.i = (u32)battle_stunt_hud(); return r; }
static PPRet hb_player_hud(const PPArg *a) { RET0; battle_player_hud((CarSlot *)nat_ptr(AI(0)), (s32)AI(1)); return r; }
static PPRet hb_score_add(const PPArg *a) { RET0; battle_score_add((s32)AI(0), (s32)AI(1), (s32)AI(2)); return r; }
static PPRet hb_kill_credit(const PPArg *a) { RET0; battle_kill_credit((s32)AI(0), (s32)AI(1), (s32)AI(2)); return r; }
static PPRet hb_bomb(const PPArg *a) { RET0; battle_bomb((EffectNode *)nat_ptr(AI(0)), (s32)AI(1)); return r; }

/* Registration fix: an image-B function is only that
 * function while image B is resident (the front end shares the addresses).
 * Overlay-range entries dispatch through pp_ovl_dispatch(2, ...): image B
 * resident -> the battle port; otherwise the resident image's code (ROM in
 * validation, loud stub in production). Main-image entries run directly. */
#define HI(id, nm, ad, sg, rt, fn) \
    static PPRet hbo_##id(const PPArg *a) { return ((ad) >= PP_OVL_LO && (ad) < PP_OVL_HI) ? pp_ovl_dispatch(2, fn, a) : fn(a); } \
    static const PPPortInfo hbi_##id = { nm, ad, sg, rt, 32, hbo_##id, 'h' };
HI(A400,  "battle_nop", 0x8038A400u, "", 'v', hb_battle_nop)
HI(A8CC,  "battle_scorch_reset", 0x8038A8CCu, "", 'v', hb_battle_scorch_reset)
HI(AA14,  "battle_lock_release", 0x8038AA14u, "i", 'v', hb_lock_release)
HI(AA8C,  "battle_player_hud", 0x8038AA8Cu, "ii", 'v', hb_player_hud)
HI(CB20,  "battle_smoke_trails", 0x8038CB20u, "", 'v', hb_battle_smoke_trails)
HI(D054,  "battle_spawn_particle", 0x8038D054u, "iii", 'i', hb_spawn_particle)
HI(D1A8,  "battle_init_fx_pools", 0x8038D1A8u, "", 'v', hb_battle_fx_pools_init)
HI(D798,  "battle_radial_damage", 0x8038D798u, "iiifi", 'v', hb_radial_damage)
HI(DDDC,  "battle_homing_steer", 0x8038DDDCu, "i", 'v', hb_homing_steer)
HI(E114,  "battle_weapons_update", 0x8038E114u, "", 'v', hb_battle_weapons_update)
HI(F568,  "battle_auto_aim", 0x8038F568u, "i", 'v', hb_auto_aim)
HI(FCE0,  "battle_frame", 0x8038FCE0u, "", 'v', hb_battle_frame)
HI(908D0, "battle_init", 0x803908D0u, "", 'v', hb_battle_init)
HI(90B10, "battle_shield_respawn", 0x80390B10u, "", 'v', hb_battle_shield_respawn)
HI(90D38, "battle_health_respawn", 0x80390D38u, "", 'v', hb_battle_health_respawn)
HI(90F60, "battle_pickups_frame", 0x80390F60u, "", 'v', hb_battle_pickups_frame)
HI(9133C, "battle_pickup_setup", 0x8039133Cu, "i", 'v', hb_pickup_setup)
HI(91490, "battle_counter_inc", 0x80391490u, "", 'v', hb_battle_counter_inc)
HI(914A8, "battle_counter_clear", 0x803914A8u, "", 'v', hb_battle_counter_clear)
HI(914B4, "battle_hit_event", 0x803914B4u, "iii", 'v', hb_hit_event)
HI(91650, "battle_status_icons", 0x80391650u, "", 'i', hb_status_icons)
HI(91864, "battle_weapon_icons", 0x80391864u, "", 'i', hb_weapon_icons)
HI(91B00, "battle_icons", 0x80391B00u, "", 'v', hb_battle_icons)
HI(9244C, "battle_hud_teardown", 0x8039244Cu, "", 'v', hb_battle_hud_teardown)
HI(925D0, "battle_hud_setup", 0x803925D0u, "", 'v', hb_battle_hud_setup)
HI(92894, "stunt_score_hud", 0x80392894u, "i", 'i', hb_stunt_hud)
HI(92FE4, "battle_healthbar", 0x80392FE4u, "i", 'i', hb_healthbar)
HI(93518, "battle_ammo_hud", 0x80393518u, "i", 'i', hb_ammo_hud)
HI(936A8, "battle_scoreboard_hud", 0x803936A8u, "i", 'i', hb_scoreboard_hud)
HI(C55E4, "battle_kill_credit", 0x800C55E4u, "iii", 'v', hb_kill_credit)
HI(F7E30, "battle_score_add", 0x800F7E30u, "iii", 'v', hb_score_add)
HI(C7F4,  "battle_mine_trigger", 0x8010C7F4u, "i", 'v', hb_mine_trigger)
HI(C974,  "battle_bomb", 0x8010C974u, "ii", 'v', hb_bomb)
HI(D3C0,  "battle_pickup", 0x8010D3C0u, "i", 'v', hb_pickup)

/* native ports of their own files (game/battle/battle_*.c) */
extern const PPPortInfo pp_info_battle_apply_damage, pp_info_battle_player_reset, pp_info_battle_hud_attach, pp_info_battle_scorch_place;

static const PPPortInfo *const pp_hand_battle_registry[] = {
    &pp_info_battle_apply_damage, &pp_info_battle_player_reset, &pp_info_battle_hud_attach, &pp_info_battle_scorch_place,
    &hbi_A400, &hbi_A8CC, &hbi_AA14, &hbi_AA8C,
    &hbi_CB20, &hbi_D054, &hbi_D1A8, &hbi_D798, &hbi_DDDC, &hbi_E114,
    &hbi_F568, &hbi_FCE0, &hbi_908D0, &hbi_90B10, &hbi_90D38,
    &hbi_90F60, &hbi_9133C, &hbi_91490, &hbi_914A8, &hbi_914B4, &hbi_91650,
    &hbi_91864, &hbi_91B00, &hbi_9244C, &hbi_925D0, &hbi_92894, &hbi_92FE4, &hbi_93518,
    &hbi_936A8, &hbi_C55E4, &hbi_F7E30, &hbi_C7F4, &hbi_C974, &hbi_D3C0,
    0 };

/* Auto-discovery entry point: the NULL-terminated table above. */
const PPPortInfo *const *hand_battle_register(void) { return pp_hand_battle_registry; }
