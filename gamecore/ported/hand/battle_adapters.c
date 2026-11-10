/* gamecore/ported/hand/battle_adapters.c — the battle / image-B ("ovl2") hand
 * ports of gamecore/battle (docs/047, docs/068) registered for pp_call
 * dispatch (hand ports are primary, docs/058 sec. 5).
 *
 * Registration: hand_battle_register() returns this file's NULL-terminated
 * PPPortInfo table (origin 'h'); the gatefix owner's auto-discovery merges it
 * into pp_hand_table. Nothing here edits hand_adapters.c.
 *
 * Build: one translation unit. The battle sources are compiled here with
 * BX_ON_PP, i.e. on gamecore/core's mirror through rt/pp_rt.h, and their
 * external calls (bx_ext_invoke) go through pp_call (battle/prod/bx_ext_pp.c):
 * no battle-local stub table exists in this build.
 *
 * Validation of every function: gamecore/battle/test.sh (ROM-vs-C oracle on
 * real RDRAM dumps + designed perturbations, ROM branch coverage; mutation:
 * battle/test/mutate.py). Calling conventions: arguments arrive as N64 values;
 * functions whose ROM frame holds locals passed by address (or a carried
 * stack word) get a shadow frame of the ROM's size (PP_FRAME), passed as `sp`.
 * IPA functions whose ROM inputs are callee-saved registers (s1..s5) are
 * called only from inside image B, which is all C here; they are not
 * registered (a generated caller could not supply s-registers anyway). */
#ifndef BX_ON_PP
#define BX_ON_PP 1
#endif
#include "pp_rt.h"
#include "../../battle/src/bx_mem.c"
#include "../../battle/src/battle_core.c"
#include "../../battle/src/battle_hud.c"
#include "../../battle/src/battle_hud2.c"
#include "../../battle/src/battle_hud3.c"
#include "../../battle/src/battle_main.c"
#include "../../battle/src/battle_main2.c"
#include "../../battle/src/battle_update.c"
#include "../../battle/src/battle_weapons.c"
#include "../../battle/src/battle_rules.c"
#include "../../battle/prod/bx_ext_pp.c"

#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define AI(k) (a[k].v.i)

/* ---- no-argument void functions ---------------------------------------- */
#define VOID0(fn) static PPRet hb_##fn(const PPArg *a) { RET0; (void)a; fn(); return r; }
VOID0(b_8038A400) VOID0(b_8038CB10) VOID0(b_8038CB18) VOID0(b_8038F560) VOID0(b_8038FCD8)
VOID0(b_80390B00) VOID0(b_80390B08) VOID0(b_80391640) VOID0(b_80391648) VOID0(b_803925C8)
VOID0(b_8038D1A8_init_fx_pools) VOID0(b_80391490_counter_inc) VOID0(b_803914A8_counter_clear)
VOID0(b_8038E114_weapons_update) VOID0(b_8038FCE0_battle_frame) VOID0(b_8038CB20)
VOID0(b_8038A8CC_scorch_reset) VOID0(b_803908D0_battle_init) VOID0(b_8039244C_hud_teardown)
VOID0(b_80390D38_health_respawn) VOID0(b_80390B10_shield_respawn) VOID0(b_80390F60_pickups_frame)
VOID0(b_803925D0_hud_setup)

/* ---- argument functions ------------------------------------------------- */
static PPRet hb_8038CA24(const PPArg *a) { RET0; b_8038CA24_player_battle_reset((s32)AI(0)); return r; }
static PPRet hb_8038D3A4(const PPArg *a) { RET0; b_8038D3A4_apply_damage(AI(0), AI(1), (s32)AI(2)); return r; }
static PPRet hb_8038D798(const PPArg *a) { RET0; b_8038D798_radial_damage(AI(0), AI(1), (s32)AI(2), a[3].v.f, (s32)AI(4)); return r; }
static PPRet hb_803914B4(const PPArg *a) { RET0; b_803914B4_hit_event((s32)AI(0), (s32)AI(1), (s32)AI(2)); return r; }
static PPRet hb_8038D054(const PPArg *a) { RET0; r.i = b_8038D054_spawn_particle((s32)AI(0), AI(1), AI(2)); return r; }
static PPRet hb_8038DDDC(const PPArg *a) { RET0; b_8038DDDC_homing_steer(AI(0)); return r; }
static PPRet hb_8038F568(const PPArg *a) { RET0; b_8038F568_auto_aim(AI(0)); return r; }
static PPRet hb_8038AA14(const PPArg *a) { RET0; b_8038AA14_lock_release((s32)AI(0)); return r; }
static PPRet hb_8038C910(const PPArg *a) { RET0; b_8038C910_hud_attach((s32)AI(0)); return r; }
static PPRet hb_8010D3C0(const PPArg *a) { RET0; b_8010D3C0_pickup(AI(0)); return r; }
static PPRet hb_8010C7F4(const PPArg *a) { RET0; b_8010C7F4_mine_trigger(AI(0)); return r; }
static PPRet hb_8039133C(const PPArg *a) { RET0; b_8039133C_pickup_setup((s32)AI(0)); return r; }
static PPRet hb_80393518(const PPArg *a) { RET0; r.i = (u32)b_80393518_ammo_hud(AI(0)); return r; }
static PPRet hb_803936A8(const PPArg *a) { RET0; r.i = (u32)b_803936A8_scoreboard_hud(AI(0)); return r; }
/* docs/068 */
static PPRet hb_80392FE4(const PPArg *a) { RET0; r.i = (u32)b_80392FE4_healthbar(AI(0)); return r; }
static PPRet hb_80391650(const PPArg *a) { RET0; (void)a; { PP_FRAME(fp, 0x58); r.i = (u32)b_80391650_status_icons(fp); } return r; }
static PPRet hb_80391864(const PPArg *a) { RET0; (void)a; { PP_FRAME(fp, 0x58); r.i = (u32)b_80391864_weapon_icons(fp); } return r; }
static PPRet hb_80391B00(const PPArg *a) { RET0; (void)a; { PP_FRAME(fp, 0x150); b_80391B00_battle_icons(fp); } return r; }
static PPRet hb_8038A408(const PPArg *a) { RET0; { PP_FRAME(fp, 0xF8); b_8038A408_scorch_place(AI(0), (s32)AI(1), fp); } return r; }
static PPRet hb_80392894(const PPArg *a) { RET0; { PP_FRAME(fp, 0xB8); r.i = (u32)b_80392894_stunt_hud(AI(0), fp); } return r; }
static PPRet hb_8038AA8C(const PPArg *a) { RET0; { PP_FRAME(fp, 0x88); b_8038AA8C_player_hud(AI(0), (s32)AI(1), fp); } return r; }
static PPRet hb_800F7E30(const PPArg *a) { RET0; m_800F7E30_score_add((s32)AI(0), (s32)AI(1), (s32)AI(2)); return r; }
static PPRet hb_800F7E70(const PPArg *a) { RET0; (void)a; m_800F7E70_score_reset(); return r; }
static PPRet hb_800C55E4(const PPArg *a) { RET0; m_800C55E4_kill_credit((s32)AI(0), (s32)AI(1), (s32)AI(2)); return r; }
static PPRet hb_8010C974(const PPArg *a) { RET0; { PP_FRAME(fp, 0x188); b_8010C974_bomb(AI(0), (s32)AI(1), fp); } return r; }

/* Registration fix (docs/073 sec. 1): an image-B function is only that
 * function while image B is resident (the front end shares the addresses).
 * Overlay-range entries dispatch through pp_ovl_dispatch(2, ...): image B
 * resident -> the battle port; otherwise the resident image's code (ROM in
 * validation, loud stub in production). Main-image entries run directly. */
#define HI(id, nm, ad, sg, rt, fn) \
    static PPRet hbo_##id(const PPArg *a) { return ((ad) >= PP_OVL_LO && (ad) < PP_OVL_HI) ? pp_ovl_dispatch(2, fn, a) : fn(a); } \
    static const PPPortInfo hbi_##id = { nm, ad, sg, rt, 32, hbo_##id, 'h' };
HI(A400,  "ovl2_empty_8038A400", 0x8038A400u, "", 'v', hb_b_8038A400)
HI(A408,  "battle_scorch_place", 0x8038A408u, "ii", 'v', hb_8038A408)
HI(A8CC,  "battle_scorch_reset", 0x8038A8CCu, "", 'v', hb_b_8038A8CC_scorch_reset)
HI(AA14,  "battle_lock_release", 0x8038AA14u, "i", 'v', hb_8038AA14)
HI(AA8C,  "battle_player_hud", 0x8038AA8Cu, "ii", 'v', hb_8038AA8C)
HI(C910,  "battle_hud_attach", 0x8038C910u, "i", 'v', hb_8038C910)
HI(CA24,  "battle_player_reset", 0x8038CA24u, "i", 'v', hb_8038CA24)
HI(CB10,  "ovl2_empty_8038CB10", 0x8038CB10u, "", 'v', hb_b_8038CB10)
HI(CB18,  "ovl2_empty_8038CB18", 0x8038CB18u, "", 'v', hb_b_8038CB18)
HI(CB20,  "battle_smoke_trails", 0x8038CB20u, "", 'v', hb_b_8038CB20)
HI(D054,  "battle_spawn_particle", 0x8038D054u, "iii", 'i', hb_8038D054)
HI(D1A8,  "battle_init_fx_pools", 0x8038D1A8u, "", 'v', hb_b_8038D1A8_init_fx_pools)
HI(D3A4,  "battle_apply_damage", 0x8038D3A4u, "iii", 'v', hb_8038D3A4)
HI(D798,  "battle_radial_damage", 0x8038D798u, "iiifi", 'v', hb_8038D798)
HI(DDDC,  "battle_homing_steer", 0x8038DDDCu, "i", 'v', hb_8038DDDC)
HI(E114,  "battle_weapons_update", 0x8038E114u, "", 'v', hb_b_8038E114_weapons_update)
HI(F560,  "ovl2_empty_8038F560", 0x8038F560u, "", 'v', hb_b_8038F560)
HI(F568,  "battle_auto_aim", 0x8038F568u, "i", 'v', hb_8038F568)
HI(FCD8,  "ovl2_empty_8038FCD8", 0x8038FCD8u, "", 'v', hb_b_8038FCD8)
HI(FCE0,  "battle_frame", 0x8038FCE0u, "", 'v', hb_b_8038FCE0_battle_frame)
HI(908D0, "battle_init", 0x803908D0u, "", 'v', hb_b_803908D0_battle_init)
HI(90B00, "ovl2_empty_80390B00", 0x80390B00u, "", 'v', hb_b_80390B00)
HI(90B08, "ovl2_empty_80390B08", 0x80390B08u, "", 'v', hb_b_80390B08)
HI(90B10, "battle_shield_respawn", 0x80390B10u, "", 'v', hb_b_80390B10_shield_respawn)
HI(90D38, "battle_health_respawn", 0x80390D38u, "", 'v', hb_b_80390D38_health_respawn)
HI(90F60, "battle_pickups_frame", 0x80390F60u, "", 'v', hb_b_80390F60_pickups_frame)
HI(9133C, "battle_pickup_setup", 0x8039133Cu, "i", 'v', hb_8039133C)
HI(91490, "battle_counter_inc", 0x80391490u, "", 'v', hb_b_80391490_counter_inc)
HI(914A8, "battle_counter_clear", 0x803914A8u, "", 'v', hb_b_803914A8_counter_clear)
HI(914B4, "battle_hit_event", 0x803914B4u, "iii", 'v', hb_803914B4)
HI(91640, "ovl2_empty_80391640", 0x80391640u, "", 'v', hb_b_80391640)
HI(91648, "ovl2_empty_80391648", 0x80391648u, "", 'v', hb_b_80391648)
HI(91650, "battle_status_icons", 0x80391650u, "", 'i', hb_80391650)
HI(91864, "battle_weapon_icons", 0x80391864u, "", 'i', hb_80391864)
HI(91B00, "battle_icons", 0x80391B00u, "", 'v', hb_80391B00)
HI(9244C, "battle_hud_teardown", 0x8039244Cu, "", 'v', hb_b_8039244C_hud_teardown)
HI(925C8, "ovl2_empty_803925C8", 0x803925C8u, "", 'v', hb_b_803925C8)
HI(925D0, "battle_hud_setup", 0x803925D0u, "", 'v', hb_b_803925D0_hud_setup)
HI(92894, "stunt_score_hud", 0x80392894u, "i", 'i', hb_80392894)
HI(92FE4, "battle_healthbar", 0x80392FE4u, "i", 'i', hb_80392FE4)
HI(93518, "battle_ammo_hud", 0x80393518u, "i", 'i', hb_80393518)
HI(936A8, "battle_scoreboard_hud", 0x803936A8u, "i", 'i', hb_803936A8)
HI(C55E4, "battle_kill_credit", 0x800C55E4u, "iii", 'v', hb_800C55E4)
HI(F7E30, "battle_score_add", 0x800F7E30u, "iii", 'v', hb_800F7E30)
HI(F7E70, "battle_score_reset", 0x800F7E70u, "", 'v', hb_800F7E70)
HI(C7F4,  "battle_mine_trigger", 0x8010C7F4u, "i", 'v', hb_8010C7F4)
HI(C974,  "battle_bomb", 0x8010C974u, "ii", 'v', hb_8010C974)
HI(D3C0,  "battle_pickup", 0x8010D3C0u, "i", 'v', hb_8010D3C0)

static const PPPortInfo *const pp_hand_battle_registry[] = {
    &hbi_A400, &hbi_A408, &hbi_A8CC, &hbi_AA14, &hbi_AA8C, &hbi_C910, &hbi_CA24, &hbi_CB10, &hbi_CB18,
    &hbi_CB20, &hbi_D054, &hbi_D1A8, &hbi_D3A4, &hbi_D798, &hbi_DDDC, &hbi_E114, &hbi_F560,
    &hbi_F568, &hbi_FCD8, &hbi_FCE0, &hbi_908D0, &hbi_90B00, &hbi_90B08, &hbi_90B10, &hbi_90D38,
    &hbi_90F60, &hbi_9133C, &hbi_91490, &hbi_914A8, &hbi_914B4, &hbi_91640, &hbi_91648, &hbi_91650,
    &hbi_91864, &hbi_91B00, &hbi_9244C, &hbi_925C8, &hbi_925D0, &hbi_92894, &hbi_92FE4, &hbi_93518,
    &hbi_936A8, &hbi_C55E4, &hbi_F7E30, &hbi_F7E70, &hbi_C7F4, &hbi_C974, &hbi_D3C0,
    0 };

/* Auto-discovery entry point (docs/068): the NULL-terminated table above. */
const PPPortInfo *const *hand_battle_register(void) { return pp_hand_battle_registry; }
