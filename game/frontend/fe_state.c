/*
 * fe_state — the front-end game-state machine.
 *
 * The front end is a bitmask state machine: 0x801174B4 is the current state (one bit), 0x801174B8 the next state (written by set_next_game_state), 0x801174BC the state-entry latch.
 * fe_set_next_game_state_800B5570 stores the next state. fe_state_dispatch_800FD238 runs once per frame and calls exactly one handler for the current state bit (start-up 0x2, title
 * 0x40000000, after-title 0x4, attract 0x8, main menu 0x10, 0x2000, players 0x20, mode select 0x40, circuit select 0x4000, track select 0x80, car select 0x100, options 0x200, 0x400, audio
 * 0x800, video 0x1000, Controller Pak 0x04000000, cheats 0x08000000), then scrolls the screen point lists and runs pak_note_scan(0, 0). The observed sequence is 0x1 boot, 0x2, 0x4, 0x8 attract
 * or title, 0x10 main menu, 0x20 players, 0x40 select mode, 0x80 select track, 0x100 car select, 0x80000, 0x200000, 0x400000 race.
 *
 * ROM: 0x800B5570 (12 bytes)  set_next_game_state
 * ROM: 0x800FD238 (484 bytes)  state_dispatch
 */
#include "fe_native.h"

/* set_next_game_state — 0x800B5570 (main, 12 B). T1 hand port.
 * Validation: differential vs ROM code (test/fe_diff.c scenario "next_state"). */
void fe_set_next_game_state_800B5570(u32 state)
{
    fe_w32(0x801174B8u, state);
}

/* front-end per-frame state dispatcher — 0x800FD238 (main, 484 B). T1 hand port.
 * Validation: differential vs ROM code for every state bit
 * (test/fe_diff.c scenarios "dispatch_*"). */
void fe_state_dispatch_800FD238(void)
{
    u32 sp = fe_frame_push(0x18);
    u32 s = fe_r32(0x801174B4u);

    if (s & 0x2)               fe_inv0(0x8039A2A0u);
    else if (s & 0x40000000u)  fe_inv0(0x8038A400u);
    else if (s & 0x4)          fe_inv0(0x8038F454u);
    else if (s & 0x8)          fe_inv0(0x800FD024u);   /* attract / title */
    else if (s & 0x10) {                                /* MAIN MENU */
        fe_w8(0x80140A04u, 0);
        u32 v = fe_inv2(0x80097694u, 0x36, (u32)-1);
        fe_inv1(0x800965BCu, v);
        fe_inv0(0x80390418u);
    }
    else if (s & 0x2000)       fe_inv0(0x80394058u);
    else if (s & 0x20)         fe_inv0(0x8039842Cu);   /* players ("PLAYER 1") */
    else if (s & 0x40)         fe_inv0(0x80399D10u);   /* SELECT MODE */
    else if (s & 0x4000)       fe_inv0(0x8039C140u);   /* circuit select */
    else if (s & 0x80)         fe_inv0(0x8038E5DCu);   /* SELECT TRACK */
    else if (s & 0x100)        fe_inv0(0x803A1EACu);   /* car select */
    else if (s & 0x200)        fe_inv0(0x800DB1E0u);
    else if (s & 0x400)        fe_inv0(0x800D91A0u);
    else if (s & 0x800)        fe_inv0(0x800D7634u);
    else if (s & 0x1000)       fe_inv0(0x800B8C14u);
    else if (s & 0x04000000u)  fe_inv0(0x803990D0u);
    else if (s & 0x08000000u)  fe_inv0(0x8039C910u);

    fe_inv0(0x800FC9F8u);
    fe_inv2(0x800C813Cu, 0, 0);
    (void)sp;
    fe_frame_pop(0x18);
}
