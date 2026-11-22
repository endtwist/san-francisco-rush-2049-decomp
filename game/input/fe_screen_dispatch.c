/*
 * fe_screen_dispatch — runs the screen handler for the current front-end game state.
 *
 * Tests the game-state bits in 0x801174B4 in order and calls one handler: 0x2 start-up screen, 0x40000000 title screen,
 * 0x4 after-title screen, 0x8 debug collision, 0x10 menu screen (first clears the mirror flag 0x80140A04 and applies model
 * mirroring to resource slot 54), 0x2000, 0x20 player select, 0x40 mode select, 0x4000, 0x80 track select, 0x100,
 * 0x200 options menu input, 0x400, 0x800 audio options, 0x1000 video options, 0x4000000 (Controller Pak manager),
 * 0x8000000 (cheats). It then scrolls the screen point lists and runs pp_pak_note_scan(0, 0).
 *
 * ROM: 0x800FD238 (484 bytes)
 *
 * Native: the handlers the game has as C functions are called directly (under the harness NAT_CALL replays the recorded registry call). The handlers that live in
 * the front-end overlay (0x8038.... to 0x803A....) have no C function: they exist only as ROM code, so they stay registry calls on their code address
 * (fe_overlay_screen) until they are written. The resource slot handle is returned by one callee and handed to the next without being looked into.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

#undef fe_screen_dispatch   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void fe_screen_dispatch(void);
extern void (attract_state_run)(void);             /* physics/attract_state_run.c */
extern void pp_options_menu_input(void);           /* frontend/options_menu_input.c */
extern void (fe_mainui_frame)(void);               /* frontend/fe10_mainui.c */
extern void pp_audio_options_input(void);          /* audio/audio_options_input.c */
extern void pp_video_options_screen(void);         /* render/video_options_screen.c */
extern void pp_screen_point_lists_scroll(void);    /* frontend/screen_point_lists_scroll.c */
extern void pp_pak_note_scan(u32 a0, u32 a1);      /* save/pak_note_scan.c */
extern void pp_res_models_mirror_apply(s32 index); /* memory/res_models_mirror_apply.c */
extern s32 pp_res_slot_find(s32 arg0, s8 arg1);    /* memory/res_slot_find.c */

/* a screen handler of the front-end overlay: ROM code only, run through the registry on its entry address */
static void fe_overlay_screen(u32 entry, const char *name)
{
    (void)pp_call_i(entry, "", name, 0);
}

/* fe_screen_dispatch @ 0x800FD238 */
void fe_screen_dispatch(void)
{
    s32 state = (s32)gstate;
    s32 slot;
    if (state & 2) {
        fe_overlay_screen(0x8039A2A0u, "fe_startup_screen");
    } else if (state & 1073741824) {
        fe_overlay_screen(0x8038A400u, "fe_pak_check_screen");
    } else if (state & 4) {
        fe_overlay_screen(0x8038F454u, "fe_after_title_screen");
    } else if (state & 8) {
        NAT_CALL(attract_state_run(), (attract_state_run)());
    } else if (state & 16) {
        mirror_b.unk_0_0 = 0;
        NAT_CALL(slot = res_slot_find(54, (s8)-1), slot = pp_res_slot_find(54, -1));
        NAT_CALL(res_models_mirror_apply(slot), pp_res_models_mirror_apply(slot));
        fe_overlay_screen(0x80390418u, "fe_menu_screen");
    } else if (state & 8192) {
        fe_overlay_screen(0x80394058u, "func_80394058");
    } else if (state & 32) {
        fe_overlay_screen(0x8039842Cu, "fe_players_screen");
    } else if (state & 64) {
        fe_overlay_screen(0x80399D10u, "fe_mode_screen");
    } else if (state & 16384) {
        fe_overlay_screen(0x8039C140u, "func_8039c140");
    } else if (state & 128) {
        fe_overlay_screen(0x8038E5DCu, "func_8038e5dc");
    } else if (state & 256) {
        fe_overlay_screen(0x803A1EACu, "func_803a1eac");
    } else if (state & 512) {
        NAT_CALL((void)options_menu_input(), pp_options_menu_input());
    } else if (state & 1024) {
        NAT_CALL(rom_fe_mainui_frame(), (fe_mainui_frame)());
    } else if (state & 2048) {
        NAT_CALL(audio_options_input(), pp_audio_options_input());
    } else if (state & 4096) {
        NAT_CALL(video_options_screen(), pp_video_options_screen());
    } else if (state & 67108864) {
        fe_overlay_screen(0x803990D0u, "func_803990d0");
    } else if (state & 134217728) {
        fe_overlay_screen(0x8039C910u, "func_8039c910");
    }
    NAT_CALL(screen_point_lists_scroll(), pp_screen_point_lists_scroll());
    NAT_CALL(pak_note_scan(0, 0), pp_pak_note_scan(0, 0));
}

PPRet pp_thunk_fe_screen_dispatch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    fe_screen_dispatch();
    return r;
}
const PPPortInfo pp_info_fe_screen_dispatch = { "fe_screen_dispatch", 0x800FD238u, "", 'v', 32, pp_thunk_fe_screen_dispatch, 'g' };
