/* ============================================================================
 * Front-end game-state machine (core gamecode, main segment).
 *
 * The whole front end is a bitmask state machine:
 *   0x801174B4  current game state (one bit set)
 *   0x801174B8  next game state     (written by set_next_game_state)
 *   0x801174BC  state-entry latch   (handlers compare it with the current
 *                                    state on entry, then set it to 1)
 * The state-change routine 0x800CA3B4 (not yet ported) copies next->current
 * and runs per-state enter actions. Every frame 0x800FD238 calls exactly one
 * per-state handler (most live in the ovl1 front-end module).
 *
 * Ground truth for the state sequence (emulator, frame-scripted input,
 * tools/frontend/run_nav.sh -> fixtures/nav_trace.log):
 *   0x1 boot -> 0x2 -> 0x4 -> 0x8 attract/title  (START)
 *   -> 0x10 main menu  (A) -> 0x20 players/"PLAYER 1"  (A)
 *   -> 0x40 SELECT MODE  (A) -> 0x80 SELECT TRACK  (A)
 *   -> 0x100 car select "PLAYER 1"  (A) -> 0x80000 -> 0x200000 -> 0x400000 race
 * ==========================================================================*/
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
