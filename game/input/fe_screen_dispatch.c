/*
 * fe_screen_dispatch — runs the screen handler for the current front-end game state.
 *
 * Tests the game-state bits in 0x801174B4 in order and calls one handler: 0x2 start-up screen, 0x40000000 title screen,
 * 0x4 after-title screen, 0x8 debug collision, 0x10 menu screen (first clears the mirror flag 0x80140A04 and applies model
 * mirroring to resource slot 54), 0x2000, 0x20 player select, 0x40 mode select, 0x4000, 0x80 track select, 0x100,
 * 0x200 options menu input, 0x400, 0x800 audio options, 0x1000 video options, 0x4000000 (Controller Pak manager),
 * 0x8000000 (cheats). It then scrolls the screen point lists and runs pak_note_scan(0, 0).
 *
 * ROM: 0x800FD238 (484 bytes)
 *
 * Native: the handlers that live in the front-end overlay (0x8038.... to 0x803A....) are called by their code address, as the
 * callees are dispatched until the overlay functions are converted (they are units of their own; no overlay exists in the end
 * state). The resource slot handle is returned by one callee and handed to the next without being looked into.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

#undef fe_screen_dispatch   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void fe_screen_dispatch(void);

/* fe_screen_dispatch @ 0x800FD238 */
void fe_screen_dispatch(void)
{
    s32 state = (s32)gstate;
    if (state & 2) {
        (void)pp_call_i(0x8039A2A0u, "", "fe_startup_screen", 0);
    } else if (state & 1073741824) {
        (void)pp_call_i(0x8038A400u, "", "fe_pak_check_screen", 0);
    } else if (state & 4) {
        (void)pp_call_i(0x8038F454u, "", "fe_after_title_screen", 0);
    } else if (state & 8) {
        attract_state_run();
    } else if (state & 16) {
        mirror_b.unk_0_0 = 0;
        res_models_mirror_apply(res_slot_find(54, (s8)-1));
        (void)pp_call_i(0x80390418u, "", "fe_menu_screen", 0);
    } else if (state & 8192) {
        (void)pp_call_i(0x80394058u, "", "func_80394058", 0);
    } else if (state & 32) {
        (void)pp_call_i(0x8039842Cu, "", "fe_players_screen", 0);
    } else if (state & 64) {
        (void)pp_call_i(0x80399D10u, "", "fe_mode_screen", 0);
    } else if (state & 16384) {
        (void)pp_call_i(0x8039C140u, "", "func_8039c140", 0);
    } else if (state & 128) {
        (void)pp_call_i(0x8038E5DCu, "", "func_8038e5dc", 0);
    } else if (state & 256) {
        (void)pp_call_i(0x803A1EACu, "", "func_803a1eac", 0);
    } else if (state & 512) {
        options_menu_input();
    } else if (state & 1024) {
        rom_fe_mainui_frame();
    } else if (state & 2048) {
        audio_options_input();
    } else if (state & 4096) {
        video_options_screen();
    } else if (state & 67108864) {
        (void)pp_call_i(0x803990D0u, "", "func_803990d0", 0);
    } else if (state & 134217728) {
        (void)pp_call_i(0x8039C910u, "", "func_8039c910", 0);
    }
    screen_point_lists_scroll();
    pak_note_scan(0, 0);
}

PPRet pp_thunk_fe_screen_dispatch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    fe_screen_dispatch();
    return r;
}
const PPPortInfo pp_info_fe_screen_dispatch = { "fe_screen_dispatch", 0x800FD238u, "", 'v', 32, pp_thunk_fe_screen_dispatch, 'g' };
