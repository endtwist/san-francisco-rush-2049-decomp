/*
 * fe_screen_dispatch — runs the screen handler for the current front-end game state.
 *
 * Tests the game-state bits in gstate in order and calls one handler: 0x2 start-up screen, 0x40000000 title screen,
 * 0x4 after-title screen, 0x8 debug collision, 0x10 menu screen (first clears the mirror flag mirror_b and applies model
 * mirroring to resource slot 54), 0x2000, 0x20 player select, 0x40 mode select, 0x4000, 0x80 track select, 0x100,
 * 0x200 options menu input, 0x400, 0x800 audio options, 0x1000 video options, 0x4000000 (Controller Pak manager),
 * 0x8000000 (cheats). It then scrolls the screen point lists and runs pp_pak_note_scan(0, 0).
 *
 * ROM: 0x800FD238 (484 bytes)
 *
 * Native: every handler is a C function called directly (the front-end screens of the overlay, fe10_*.c and boot_*.c). The resource slot handle is returned
 * by one callee and handed to the next without being looked into.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "rom_calls.h"


void fe_screen_dispatch(void);

/* The online screens (boot_online.c, opt-in, not original behaviour) install these two hooks when the online option is on; with them NULL
 * this is the original dispatcher. pre runs first: it returns nonzero when the online screens ran the frame (state bit 0x10000000), and
 * sets *menu when the main menu is on screen; post runs after the handler with that flag. */
int (*fe_online_frame_pre)(int *menu);
void (*fe_online_frame_post)(int menu);
extern void (attract_state_run)(void);             /* physics/attract_state_run.c */
extern void pp_options_menu_input(void);           /* frontend/options_menu_input.c */
extern void (fe_mainui_frame)(void);               /* frontend/fe10_mainui.c */
extern void pp_audio_options_input(void);          /* audio/audio_options_input.c */
extern void pp_video_options_screen(void);         /* render/video_options_screen.c */
extern void pp_screen_point_lists_scroll(void);    /* frontend/screen_point_lists_scroll.c */
extern void pp_pak_note_scan(u32 a0, u32 a1);      /* save/pak_note_scan.c */
extern void pp_res_models_mirror_apply(s32 index); /* memory/res_models_mirror_apply.c */
extern s32 pp_res_slot_find(s32 arg0, s8 arg1);    /* memory/res_slot_find.c */
extern void fe_startup_screen(void);               /* boot/boot_frontend.c */
extern void fe_pak_check_screen(void);             /* boot/boot_frontend.c */
extern void fe_after_title_screen(void);           /* boot/boot_frontend.c */
extern void fe_menu_screen(void);                  /* boot/boot_frontend.c */
extern void fe_players_screen(void);               /* boot/boot_players.c */
extern void fe_mode_screen(void);                  /* boot/boot_mode.c */
extern void fe_rec_screen(void);                   /* frontend/fe10_ptrec.c */
extern void fe_cir_screen(void);                   /* frontend/fe10_ptcir.c */
extern void fe_track_screen(void);                 /* frontend/fe10_track.c */
extern void fe_car_screen(void);                   /* frontend/fe10_car.c */
extern void fe_pak_screen(void);                   /* frontend/fe10_ptpak.c */
extern void fe_cheats_screen(void);                /* frontend/fe10_cheats.c */

/* fe_screen_dispatch @ 0x800FD238 */
void fe_screen_dispatch(void)
{
    s32 state;
    s32 slot;
    int online_menu = 0;
    if (fe_online_frame_pre != NULL && fe_online_frame_pre(&online_menu))
        return;
    state = (s32)gstate;
    if (state & 2) {
        fe_startup_screen();
    } else if (state & 1073741824) {
        fe_pak_check_screen();
    } else if (state & 4) {
        fe_after_title_screen();
    } else if (state & 8) {
        (attract_state_run)();
    } else if (state & 16) {
        mirror_b.mirrored = 0;
        slot = pp_res_slot_find(54, -1);
        pp_res_models_mirror_apply(slot);
        fe_menu_screen();
    } else if (state & 8192) {
        fe_rec_screen();
    } else if (state & 32) {
        fe_players_screen();
    } else if (state & 64) {
        fe_mode_screen();
    } else if (state & 16384) {
        fe_cir_screen();
    } else if (state & 128) {
        fe_track_screen();
    } else if (state & 256) {
        fe_car_screen();
    } else if (state & 512) {
        pp_options_menu_input();
    } else if (state & 1024) {
        (fe_mainui_frame)();
    } else if (state & 2048) {
        pp_audio_options_input();
    } else if (state & 4096) {
        pp_video_options_screen();
    } else if (state & 67108864) {
        fe_pak_screen();
    } else if (state & 134217728) {
        fe_cheats_screen();
    }
    pp_screen_point_lists_scroll();
    pp_pak_note_scan(0, 0);
    if (fe_online_frame_post != NULL)
        fe_online_frame_post(online_menu);
}

PPRet pp_thunk_fe_screen_dispatch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    fe_screen_dispatch();
    return r;
}
const PPPortInfo pp_info_fe_screen_dispatch = { "fe_screen_dispatch", 0x800FD238u, "", 'v', 32, pp_thunk_fe_screen_dispatch, 'g' };
