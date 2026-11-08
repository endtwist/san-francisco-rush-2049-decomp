/* Differential scenarios. Fixtures (fixtures/NAME.bin.gz, de-swapped on load):
 *   title    state 0x8   frame 880  (attract/title)
 *   mainmenu state 0x10  frame 1180
 *   players  state 0x20  frame 1480
 *   mode     state 0x40  frame 1780 (SELECT MODE)
 *   track    state 0x80  frame 2080 (SELECT TRACK)
 *   car      state 0x100 frame 2380 (car select)
 * all from one frame-scripted emulator run (fixtures/nav_script.txt). */

#define ST   0x801174B4u
#define NEXT 0x801174B8u
#define LAT  0x801174BCu
#define CTL  0x8015694Cu
#define MSEL 0x803B469Cu
#define MCONF 0x803B46A0u
#define MSETUP 0x803B4678u
#define PIDX 0x8014A108u

#define DISPATCH(nm, bits) \
    { "dispatch_" nm, "mode", 0x800FD238u, {0}, {0x800FD238u}, {{ST, 4, bits}}, {{0x80097694u, 0x1234}} }

/* players handler + every per-player sub-state function it reaches */
#define PLAYERS_SUBS 0x8039842Cu, 0x80394564u, 0x80394834u, 0x803949CCu, 0x80394B00u, 0x80394DD8u, 0x80395E24u, \
    0x80395E8Cu, 0x803968C0u, 0x80396EE8u, 0x80396F44u, 0x80396FA0u, 0x80397FFCu
/* per-player controller block 0x8014A118 (stride 0x4C): +4 = edge (pressed this
 * frame), +0xC = held. The players/car handlers read THESE, not 0x8015694C. */
#define P0EDGE 0x8014A11Cu
#define P0HELD 0x8014A124u
#define PCUR   0x803BAD80u   /* players screen: player 0 cursor row (0..13) */
#define PREADY 0x803BADB8u   /* players screen: player 0 ready flag (s8) */
#define MODE_EXEC {0x80399D10u, 0x80399394u}
#define MODE_RETS {0x800F7644u, 1, 0}

#define TXT_EXEC 0x800A6244u, 0x800A61B0u, 0x800B71A0u, 0x800B3FA4u, 0x800B3D18u, 0x800B3F50u, 0x800B3F00u, \
    0x800B42F0u, 0x800B4200u, 0x80097694u, 0x800B41C0u

static const Scenario scenarios[] = {
    /* ---- core: set_next_game_state ---- */
    { "next_state", "mode", 0x800B5570u, {0x80}, {0x800B5570u}, {{0}}, {{0}} },

    /* ---- core: per-frame state dispatcher, one scenario per state bit ---- */
    DISPATCH("0002", 0x2), DISPATCH("40000000", 0x40000000u), DISPATCH("0004", 0x4),
    DISPATCH("0008", 0x8), DISPATCH("0010", 0x10), DISPATCH("2000", 0x2000),
    DISPATCH("0020", 0x20), DISPATCH("0040", 0x40), DISPATCH("4000", 0x4000),
    DISPATCH("0080", 0x80), DISPATCH("0100", 0x100), DISPATCH("0200", 0x200),
    DISPATCH("0400", 0x400), DISPATCH("0800", 0x800), DISPATCH("1000", 0x1000),
    DISPATCH("04000000", 0x04000000u), DISPATCH("08000000", 0x08000000u),
    DISPATCH("none", 0x00080000u), DISPATCH("multi_10_40", 0x50),

    /* ---- ovl1 mode select: item_active ---- */
    { "mode_item_active_0", "mode", 0x80399394u, {0}, {0x80399394u}, {{0}}, {MODE_RETS} },
    { "mode_item_active_5u", "mode", 0x80399394u, {5}, {0x80399394u}, {{0}}, {MODE_RETS} },
    { "mode_item_active_5l", "mode", 0x80399394u, {5}, {0x80399394u}, {{0}}, {{0x800F7644u, 0}} },
    { "mode_item_active_6", "mode", 0x80399394u, {6}, {0x80399394u}, {{0}}, {MODE_RETS} },
    { "mode_item_active_row2", "mode", 0x80399394u, {3}, {0x80399394u}, {{PIDX, 2, 2}}, {MODE_RETS} },

    /* ---- ovl1 mode select: per-frame handler 0x80399D10 ---- */
    { "mode_input_idle", "mode", 0x80399D10u, {0}, MODE_EXEC, {{0}}, {MODE_RETS} },
    { "mode_input_up_wrap", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x400}}, {MODE_RETS}, .unlike = "mode_input_idle" },
    { "mode_input_up_wrap_lock5", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x400}}, {{0x800F7644u, 0}} },
    { "mode_input_up_wrap_battle", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x400}, {0x803B4686u, 1, 1}}, {MODE_RETS} },
    { "mode_input_down_battle", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x800}, {MSEL, 4, 5}, {0x803B4686u, 1, 1}}, {MODE_RETS} },
    { "mode_input_down", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x800}}, {MODE_RETS}, .unlike = "mode_input_idle" },
    { "mode_input_down_wrap", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x800}, {MSEL, 4, 5}}, {MODE_RETS} },
    { "mode_input_sel_inactive", "mode", 0x80399D10u, {0}, MODE_EXEC, {{MSEL, 4, 6}}, {MODE_RETS} },
    { "mode_input_a_sel0", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x1}}, {MODE_RETS}, .unlike = "mode_input_idle" },
    { "mode_input_a_sel3_circuit", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x2}, {MSEL, 4, 3}}, {MODE_RETS} },
    { "mode_input_a_sel4", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x3}, {MSEL, 4, 4}}, {MODE_RETS} },
    { "mode_input_b_back", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x4}}, {MODE_RETS}, .unlike = "mode_input_idle" },
    { "mode_input_a_over_up", "mode", 0x80399D10u, {0}, MODE_EXEC, {{CTL, 4, 0x401}}, {MODE_RETS} },
    { "mode_input_pending_conf1", "mode", 0x80399D10u, {0}, MODE_EXEC, {{MCONF, 4, 1}, {MSEL, 4, 2}}, {MODE_RETS} },
    { "mode_input_setup", "mode", 0x80399D10u, {0}, MODE_EXEC, {{MSETUP, 1, 0}}, {MODE_RETS} },
    { "mode_input_latch_enter", "mode", 0x80399D10u, {0}, MODE_EXEC, {{LAT, 4, 0x40}}, {MODE_RETS} },
    { "mode_input_latch_4000", "mode", 0x80399D10u, {0}, MODE_EXEC, {{LAT, 4, 0x4000}}, {MODE_RETS} },
    { "mode_input_latch_other", "mode", 0x80399D10u, {0}, MODE_EXEC, {{LAT, 4, 0x20}}, {MODE_RETS} },
    { "mode_input_abort", "mode", 0x80399D10u, {0}, MODE_EXEC, {{0x80157244u, 1, 1}}, {MODE_RETS} },
    { "mode_input_player_gone", "mode", 0x80399D10u, {0}, MODE_EXEC, {{0x80139200u, 4, 0x80146150u}}, {MODE_RETS, {0x800A361Cu, 1}} },
    { "mode_input_player_present", "mode", 0x80399D10u, {0}, MODE_EXEC, {{0x80139200u, 4, 0x80146150u}}, {MODE_RETS} },
    { "mode_input_2players", "mode", 0x80399D10u, {0}, MODE_EXEC, {{PIDX, 2, 2}, {CTL, 4, 0x800}, {0x8014A1ACu, 4, 0x80146150u}}, {MODE_RETS} },

    /* ---- T3: per-state handlers on their own screen dumps ---- */
    { "t3_main_input_idle", "mainmenu", 0x80390418u, {0}, {0x80390418u, 0x8038F744u}, {{0}}, {{0}} },
    { "t3_main_input_a", "mainmenu", 0x80390418u, {0}, {0x80390418u, 0x8038F744u}, {{CTL, 4, 0x1}}, {{0}}, .unlike = "t3_main_input_idle" },
    /* players screen (state 0x20): handler + all its per-player sub-states.
     * 0x800CCEFC is answered by the harness's partial model (fe_diff.c). */
    { "t3_players_idle", "players", 0x8039842Cu, {0}, {PLAYERS_SUBS}, {{0}}, {{0}} },
    { "t3_players_a", "players", 0x8039842Cu, {0}, {PLAYERS_SUBS}, {{P0EDGE, 4, 0x1}}, {{0}}, .unlike = "t3_players_idle" },
#define PL(nm, edge, held, cur, rdy) \
    { "t3_players_" nm, "players", 0x8039842Cu, {0}, {PLAYERS_SUBS}, \
      {{P0EDGE, 4, edge}, {P0HELD, 4, held}, {PCUR, 4, cur}, {PREADY, 1, rdy}}, {{0}}, .unlike = "t3_players_idle" }
    PL("a_cur1", 1, 0, 1, 0), PL("a_cur3", 1, 0, 3, 0), PL("a_cur11", 1, 0, 11, 0), PL("a_cur13", 1, 0, 13, 0),
    PL("c_cur0", 2, 0, 0, 0), PL("c_cur0_ready", 2, 0, 0, 1), PL("c_cur3", 2, 0, 3, 0), PL("c_cur3_ready", 2, 0, 3, 1),
    PL("c_cur11", 2, 0, 11, 0), PL("c_cur12", 2, 0, 12, 0), PL("c_cur13", 2, 0, 13, 0), PL("c_cur1", 2, 0, 1, 0),
    PL("b", 4, 0, 0, 0), PL("b_cur5", 4, 0, 5, 0),
    PL("left_cur0", 0, 0x2000, 0, 0), PL("left_cur4", 0, 0x2000, 4, 0), PL("left_cur11", 0, 0x2000, 11, 0),
    PL("right_cur0", 0, 0x1000, 0, 0), PL("right_cur4", 0, 0x1000, 4, 0), PL("right_cur12", 0, 0x1000, 12, 0),
    PL("up_cur0", 0, 0x400, 0, 0), PL("up_cur4", 0, 0x400, 4, 0), PL("up_cur13", 0, 0x400, 13, 0),
    /* other per-player sub-states (0x803BACE0, jump table 0x803B94EC), synthetic */
#define PLSUB(nm, sub, edge, held) \
    { "t3_players_sub" nm, "players", 0x8039842Cu, {0}, {PLAYERS_SUBS}, \
      {{0x803BACE0u, 4, sub}, {P0EDGE, 4, edge}, {P0HELD, 4, held}}, {{0}}, .unlike = "t3_players_idle" }
    PLSUB("1", 1, 0, 0), PLSUB("1_b", 1, 4, 0), 
    { "t3_players_sub2", "players", 0x8039842Cu, {0}, {PLAYERS_SUBS},   /* sub 2 needs the car object at +0x48 (the A path stores it) */
      {{0x803BACE0u, 4, 2}, {0x8014A160u, 4, 0x80146150u}}, {{0}}, .unlike = "t3_players_idle" },
    PLSUB("3", 3, 0, 0), PLSUB("3_a", 3, 1, 0),
    PLSUB("3_b", 3, 4, 0), PLSUB("3_down", 3, 0, 0x800), PLSUB("4", 4, 0, 0), PLSUB("4_a", 4, 1, 0), PLSUB("4_b", 4, 4, 0),
    PLSUB("4_up", 4, 0, 0x400), PLSUB("4_left", 4, 0, 0x2000), PLSUB("5", 5, 0, 0), PLSUB("5_a", 5, 1, 0),
    PLSUB("6", 6, 0, 0), PLSUB("6_b", 6, 4, 0),
    PL("down_cur0", 0, 0x800, 0, 0), PL("down_cur4", 0, 0x800, 4, 0), PL("down_cur13", 0, 0x800, 13, 0),
    { "t3_mode_anim", "mode", 0x803993ECu, {0}, {0x803993ECu, 0x80399394u}, {{0}}, {MODE_RETS} },
    { "t3_mode_setup", "mode", 0x803998C0u, {0}, {0x803998C0u}, {{0}}, {{0}} },
    { "t3_track_idle", "track", 0x8038E5DCu, {0}, {0x8038E5DCu}, {{0}}, {{0}} },
    { "t3_track_a", "track", 0x8038E5DCu, {0}, {0x8038E5DCu}, {{CTL, 4, 0x1}}, {{0}}, .unlike = "t3_track_idle" },
    { "t3_track_b", "track", 0x8038E5DCu, {0}, {0x8038E5DCu}, {{CTL, 4, 0x4}}, {{0}}, .unlike = "t3_track_idle" },
/* progression "is unlocked" queries answered 1: with 0 the option-cycling loops
 * of the car screen never terminate (both in the ROM code and the port) */
#define CAR_UNLOCKED {0x800F7620u, 1}, {0x800F75ECu, 1}, {0x800F7604u, 1}, {0x800F75D0u, 1}, {0x800F75B0u, 1}, {0x800F7644u, 1}
    { "t3_car_idle", "car", 0x803A1EACu, {0}, {0x803A1EACu}, {{0}}, {{0}} },
    { "t3_car_a", "car", 0x803A1EACu, {0}, {0x803A1EACu}, {{P0EDGE, 4, 0x1}}, {{0}}, .unlike = "t3_car_idle" },
    { "t3_car_b", "car", 0x803A1EACu, {0}, {0x803A1EACu}, {{P0EDGE, 4, 0x4}}, {{0}}, .unlike = "t3_car_idle" },
    { "t3_car_held_down", "car", 0x803A1EACu, {0}, {0x803A1EACu}, {{P0HELD, 4, 0x800}}, {{0}}, .unlike = "t3_car_idle" },
    { "t3_car_held_up", "car", 0x803A1EACu, {0}, {0x803A1EACu}, {{P0HELD, 4, 0x400}}, {{0}}, .unlike = "t3_car_idle" },
    { "t3_car_held_right", "car", 0x803A1EACu, {0}, {0x803A1EACu}, {{P0HELD, 4, 0x1000}}, {CAR_UNLOCKED}, .unlike = "t3_car_idle" },
    { "t3_car_held_left", "car", 0x803A1EACu, {0}, {0x803A1EACu}, {{P0HELD, 4, 0x2000}}, {CAR_UNLOCKED}, .unlike = "t3_car_idle" },

    /* ---- multi-frame flows through the front-end frame function 0x800FD464
     *      (state change 0x800CA3B4 + dispatcher + screen handlers), A presses
     *      injected in the controller edge word. Expected transitions from the
     *      emulator trace (fixtures/nav_trace.log): 0x40 -> 0x80 -> 0x100 -> 0x80000 */
    { "flow_mode_track_car_race", "mode", 0x800FD464u, {0},
      {0x800FD464u, 0x800CA3B4u, 0x800FD238u, 0x80399D10u, 0x80399394u, 0x8038E5DCu, 0x803A1EACu, 0x800B5570u, 0x800FBF88u},
      {{0x8002EB70u, 2, 0}}, {MODE_RETS}, 40, {0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1},
      .emu = {0x40, 0x80, 0x100, 0x80000} },
    { "flow_mode_down_a_back", "mode", 0x800FD464u, {0},
      {0x800FD464u, 0x800CA3B4u, 0x800FD238u, 0x80399D10u, 0x80399394u, 0x8038E5DCu, 0x800B5570u},
      {{0x8002EB70u, 2, 0}}, {MODE_RETS}, 8, {0, 0x800, 0, 1, 0, 0, 4, 0} },

    /* title (state 8): ovl1 is not resident in this dump (the module is DMA'd
     * in by the 8->4 enter action), so only the core part of the path runs. */
    { "flow_title_press", "title", 0x800FD464u, {0},
      {0x800FD464u, 0x800CA3B4u, 0x800FD238u, 0x800FD024u, 0x800B5570u, 0x800FBF88u},
      {{0x8002EB70u, 2, 0}}, {MODE_RETS}, 6, {0, 0, 1, 0, 0, 0} },
    /* state 4 handler with the latch the title press leaves (0x10) -> main menu */
    { "t3_state4_from_title", "mainmenu", 0x8038F454u, {0}, {0x8038F454u},
      {{ST, 4, 4}, {LAT, 4, 0x10}}, {{0}} },
    { "t3_state4_idle", "mainmenu", 0x8038F454u, {0}, {0x8038F454u},
      {{ST, 4, 4}, {LAT, 4, 1}}, {{0}} },
    { "t3_state4_a", "mainmenu", 0x8038F454u, {0}, {0x8038F454u},
      {{ST, 4, 4}, {LAT, 4, 1}, {CTL, 4, 1}}, {{0}}, .unlike = "t3_state4_idle" },
    { "flow_main_players_mode", "mainmenu", 0x800FD464u, {0},
      {0x800FD464u, 0x800CA3B4u, 0x800FD238u, 0x80390418u, 0x8038F744u, 0x8039842Cu,
       0x80394564u, 0x80394834u, 0x803949CCu, 0x80394B00u, 0x80395E24u, 0x80395E8Cu, 0x803968C0u,
       0x80396EE8u, 0x80396F44u, 0x80396FA0u, 0x80397FFCu,
       0x80399D10u, 0x80399394u, 0x800B5570u, 0x800FBF88u},
      {{0x8002EB70u, 2, 0}}, {MODE_RETS, {0x800B3F50u, 16}}, 48, {0, 1, 0, 0, 0, 0, 0, 1},
      .emu = {0x10, 0x20, 0x40} },
    /* players screen from its own emulator dump (frame 1480): A -> SELECT MODE.
     * Emulator: A at frame 1500, state 0x40 at 1501 (fixtures/nav_trace.log). */
    { "flow_players_a", "players", 0x800FD464u, {0},
      {0x800FD464u, 0x800CA3B4u, 0x800FD238u, PLAYERS_SUBS, 0x80399D10u, 0x80399394u, 0x800B5570u},
      {{0x8002EB70u, 2, 0}}, {MODE_RETS}, 8, {1, 0, 0, 0, 0, 0, 0, 0}, .emu = {0x20, 0x40} },

    /* ---- core UI helper: 3x3 matrix * vec (out to scratch RDRAM) ---- */
    { "ui_mtx3_identity", "mode", 0x800A61B0u, {0x803B4624u, 0x80400000u, 0x80150B70u}, {0x800A61B0u}, {{0}}, {{0}} },
    /* rounding-order probe: row = (1e8, -1e8, 1) . (1,1,1): only the ROM's
     * c + (a + b) order yields 1.0 (the other orders give 0.0) */
    { "ui_mtx3_rounding", "mode", 0x800A61B0u, {0x80400200u, 0x80400000u, 0x80400100u}, {0x800A61B0u},
      {{0x80400100u, 4, 0x4CBEBC20u}, {0x80400104u, 4, 0xCCBEBC20u}, {0x80400108u, 4, 0x3F800000u},
       {0x8040010Cu, 4, 0xCCBEBC20u}, {0x80400110u, 4, 0x4CBEBC20u}, {0x80400114u, 4, 0x3F800000u},
       {0x80400118u, 4, 0x4CBEBC20u}, {0x8040011Cu, 4, 0x3F800000u}, {0x80400120u, 4, 0xCCBEBC20u},
       {0x80400200u, 4, 0x3F800000u}, {0x80400204u, 4, 0x3F800000u}, {0x80400208u, 4, 0x3F800000u}}, {{0}} },
    { "ui_mtx3_items", "mode", 0x800A61B0u, {0x803B4324u, 0x80400000u, 0x803B42F4u}, {0x800A61B0u}, {{0}}, {{0}} },

    /* ---- T1 mode-select draw 0x803A6B50 (+ title_pos_calc, mtx3, item_active) ---- */
#define MDRAW_EXEC {0x803A6B50u, 0x80399394u, 0x800A6244u, 0x800A61B0u}
#define MDRAW_RETS {0x800F7644u, 1, 0}, {0x800B3F50u, 16, 0}, {0x800B71A0u, 0x50, 0}
    { "mode_draw_default", "mode", 0x803A6B50u, {0x803B4600u}, MDRAW_EXEC, {{0}}, {MDRAW_RETS} },
    { "mode_draw_static", "mode", 0x803A6B50u, {0x803B4600u}, MDRAW_EXEC, {{0x803B4634u, 4, 0}}, {MDRAW_RETS} },
    { "mode_draw_sel3_row2", "mode", 0x803A6B50u, {0x803B4600u}, MDRAW_EXEC, {{MSEL, 4, 3}, {PIDX, 2, 2}}, {MDRAW_RETS} },
    { "mode_draw_fades", "mode", 0x803A6B50u, {0x803B4600u}, MDRAW_EXEC,
      {{0x803B433Cu, 4, 0x3F000000u}, {0x803B437Cu, 4, 0x3F800000u}, {0x803B43BCu, 4, 0x40266666u},
       {0x803B43FCu, 4, 0x40400000u}, {MSEL, 4, 4}}, {MDRAW_RETS} },
    { "mode_draw_offscreen", "mode", 0x803A6B50u, {0x803B4600u}, MDRAW_EXEC,
      {{0x803B4328u, 4, 0x47C35000u}, {0x803B436Cu, 4, 0xC7C35000u}, {0x803B4398u, 4, 0x3C23D70Au}}, {MDRAW_RETS} },

    /* ---- T1 main menu: item_active + draw 0x803ADDA8 ---- */
    { "main_item_active_0", "mainmenu", 0x8038F744u, {0}, {0x8038F744u}, {{0}}, {{0}} },
    { "main_item_active_5", "mainmenu", 0x8038F744u, {5}, {0x8038F744u}, {{0}}, {{0}} },
    { "main_item_active_6", "mainmenu", 0x8038F744u, {6}, {0x8038F744u}, {{0x801164A1u, 1, 1}}, {{0}} },
    { "main_item_active_7a", "mainmenu", 0x8038F744u, {7}, {0x8038F744u}, {{0x803B65EBu, 1, 1}, {0x80156944u, 4, 0x100}}, {{0}} },
    { "main_item_active_7b", "mainmenu", 0x8038F744u, {7}, {0x8038F744u}, {{0x803B65EBu, 1, 1}, {0x80156944u, 4, 0}}, {{0}} },
#define MMDRAW_EXEC {0x803ADDA8u, 0x8038F744u, 0x800A6244u, 0x800A61B0u}
#define MMDRAW_RETS {0x800B71A0u, 0x44, 0}
    { "main_draw_default", "mainmenu", 0x803ADDA8u, {0}, MMDRAW_EXEC, {{0}}, {MMDRAW_RETS} },
    { "main_draw_players3", "mainmenu", 0x803ADDA8u, {0}, MMDRAW_EXEC, {{PIDX, 2, 3}}, {MMDRAW_RETS} },
    { "main_draw_lock", "mainmenu", 0x803ADDA8u, {0}, MMDRAW_EXEC, {{0x803B6A68u, 4, 1}, {0x803B6A6Cu, 4, 2}}, {MMDRAW_RETS} },
    { "main_draw_timers", "mainmenu", 0x803ADDA8u, {0}, MMDRAW_EXEC,
      {{0x803B6618u, 4, 0x3F000000u}, {0x803B6654u, 4, 0x3F800000u}, {0x803B6690u, 4, 0x40266666u},
       {0x803B66CCu, 4, 0x40400000u}, {0x803B65E9u, 1, 1}, {0x801164A1u, 1, 1}}, {MMDRAW_RETS} },

    /* ---- T3 core text metrics (string width / centering / line height) ---- */
    { "t3_text_width_title", "mode", 0x800B3FA4u, {0x8019E1EEu, 0xFFFFFFFFu}, {0x800B3FA4u, 0x800B3D18u}, {{0}}, {{0}} },
    { "t3_text_width_item", "mode", 0x800B3FA4u, {0x8019F984u, 0xFFFFFFFFu}, {0x800B3FA4u, 0x800B3D18u}, {{0}}, {{0}} },
    { "t3_text_width_n4", "mode", 0x800B3FA4u, {0x8019F984u, 4}, {0x800B3FA4u, 0x800B3D18u}, {{0}}, {{0}} },
    { "t3_text_center_title", "mode", 0x800B71A0u, {0x8019E1EEu, 160}, {0x800B71A0u, 0x800B3FA4u, 0x800B3D18u}, {{0}}, {{0}} },
    { "t3_line_height", "mode", 0x800B3F50u, {0}, {0x800B3F50u, 0x800B3D18u}, {{0}}, {{0}} },
    { "t3_font_height2", "mode", 0x800B3F00u, {0}, {0x800B3F00u, 0x800B3D18u}, {{0}}, {{0}} },
    /* the mode-select draw with REAL text metrics (T3) instead of model values */
    { "mode_draw_real_metrics", "mode", 0x803A6B50u, {0x803B4600u},
      {0x803A6B50u, 0x80399394u, TXT_EXEC}, {{0}}, {{0x800F7644u, 0, 0}} },
    { "main_draw_real_metrics", "mainmenu", 0x803ADDA8u, {0},
      {0x803ADDA8u, 0x8038F744u, TXT_EXEC}, {{0}}, {{0}} },

    /* ---- every screen's draw callback (element list 0x80140BF0) with real
     *      text metrics: T3 for the ones not hand-ported yet ---- */
    { "t3_draw_main_screen", "mainmenu", 0x803AE1C0u, {0x80146290u},
      {0x803AE1C0u, 0x803ADDA8u, 0x8038F744u, TXT_EXEC}, {{0}}, {{0}} },
    { "t3_draw_players_screen", "players", 0x803A9EECu, {0x801463D0u},
      {0x803A9EECu, 0x803A7B58u, 0x803A87D4u, 0x803A8B74u, 0x803A9088u, 0x80395E24u, 0x80396EE8u, 0x80396F44u, TXT_EXEC}, {{0}}, {{0}} },
    { "t3_draw_track_screen", "track", 0x803AECE4u, {0x80146690u},
      {0x803AECE4u, TXT_EXEC}, {{0}}, {{0}} },
    { "t3_draw_car_screen_a", "car", 0x803A4340u, {0x80147090u},
      {0x803A4340u, TXT_EXEC}, {{0}}, {{0x800B24ECu, 0x80400000u, 0}} },
    { "t3_draw_car_screen_b", "car", 0x803A44FCu, {0x801470D0u},
      {0x803A44FCu, TXT_EXEC}, {{0}}, {{0}} },


    /* ---- race-state handler 0x800FBF88 (states 0x40000..0x2000000), called
     *      directly with SYNTHETIC state/mode/flag pokes on the car dump: the
     *      ROM code is the oracle for every branch; all callees are modelled. ---- */
    { "race_40000_loading", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x40000}}, {{0}} },
    { "race_40000_loaded", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x40000}}, {{0x800FB2C8u, 1}} },
    { "race_80000_loading", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x80000}}, {{0}} },
    { "race_80000_loaded", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x80000}}, {{0x800FB2C8u, 1}} },
    { "race_200000", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x200000}}, {{0}} },
    { "race_200000_flag46f0", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x200000}, {0x801146F0u, 1, 1}}, {{0}} },
    { "race_200000_paused", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x200000}, {0x80114650u, 1, 1}}, {{0}} },
    { "race_100000_gm0", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 0}}, {{0}} },
    { "race_100000_gm1", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 1}}, {{0}} },
    { "race_100000_gm4", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 4}}, {{0}} },
    { "race_100000_gm4_7bc1", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 4}, {0x801407BCu, 4, 1}}, {{0}} },
    { "race_100000_gm5", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 5}}, {{0}} },
    { "race_100000_gm6", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 6}}, {{0}} },
    { "race_100000_gm6_b08", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 6}, {0x80140B08u, 4, 1}}, {{0}} },
    { "race_100000_gm2", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x100000}, {0x8014A110u, 4, 2}}, {{0}} },
    { "race_400000_gm0", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}}, {{0}} },
    { "race_400000_gm0_done", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}}, {{0x800015BCu, 1}} },
    { "race_400000_timeup", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014401Cu, 4, 0x41200000}, {0x801543CCu, 4, 0x41A00000}}, {{0}} },
    { "race_400000_abort2699", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x80142699u, 1, 1}}, {{0}} },
    { "race_400000_fecb", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8013FECBu, 1, 1}}, {{0}} },
    { "race_400000_fecb_fin", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8013FECBu, 1, 1}, {0x8014A110u, 4, 4}}, {{0x800E7DD0u, 1}, {0x800CF604u, 1}} },
    { "race_400000_fecb_gm1", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8013FECBu, 1, 1}, {0x8014A110u, 4, 1}}, {{0x800E7DD0u, 1}, {0x800CF604u, 0}} },
    { "race_400000_fecb_gm2_done", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8013FECBu, 1, 1}, {0x8014A110u, 4, 2}}, {{0x800015BCu, 1}} },
    { "race_400000_gm4", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 4}}, {{0}} },
    { "race_400000_gm4_done", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 4}}, {{0x800015BCu, 1}} },
    { "race_400000_gm4_7bc1", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 4}, {0x801407BCu, 4, 1}, {0x80140A00u, 4, 0}}, {{0}} },
    { "race_400000_gm4_7bc2", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 4}, {0x801407BCu, 4, 2}, {0x80152B98u, 4, 0x80400000u}, {0x80400040u, 2, 5}, {0x80140AD8u, 4, 3}}, {{0}} },
    { "race_400000_gm6", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 6}}, {{0}} },
    { "race_400000_gm6_b08", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 6}, {0x80140B08u, 4, 1}}, {{0x800015BCu, 1}} },
    { "race_400000_gm3_done", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 3}}, {{0x800015BCu, 1}} },
    { "race_400000_gm2_done", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 2}}, {{0x800015BCu, 1}} },
    { "race_400000_gm5_done", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x8014A110u, 4, 5}}, {{0x800015BCu, 1}} },
    { "race_400000_gm0_finished", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x400000}, {0x80152907u, 1, 1}}, {{0}} },
    { "race_1000000", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x1000000}}, {{0}} },
    { "race_2000000", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x2000000}}, {{0}} },
    { "race_800000", "car", 0x800FBF88u, {0}, {0x800FBF88u}, {{ST, 4, 0x800000}}, {{0}} },
    { 0 }
};
