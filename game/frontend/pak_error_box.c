/*
 * pak_error_box — the modal Controller Pak message box (the error callback stored in pak_error_hook.error_callback).
 *
 * pak_error_box_show(port, mode, flag_a, flag_b, poll): opens a multi-blit (the descriptor pak_box_blit) and the box (prompt_box_open(port, mode, 10,
 * 10, 300, 180)), then for each player below nplayers saves the view's fog (view_fog_get) and hides it with view_fog_set(1000, 999, 0, 0, 0, 255,
 * view). Until prompt_box_update sets the done flag it submits the frame and polls the inputs (when on thread 7) and, unless mode is 10, 11, 12 or 13,
 * scans the notes (pp_pak_note_scan). Then it removes the blit and restores every player's view fog. flag_a and flag_b are the two bytes
 * prompt_box_update fills in (the caller's retry and abort flags). poll is the routine prompt_box_update polls (pak_error_poll_is_disabled), or NULL.
 * The registry form of the callback word (addresses of the two flag bytes, the poll routine's code address) is the harness's:
 * frontend/pak_error_box_registry.c.
 *
 * ROM: 0x800DE20C pak_error_box_show (584 bytes)
 */
#include "native/types.h"
#include "native/array_idx.h"
#include "save/pak_note_cb.h"
void pp_frame_submit_and_poll_inputs(void);
void pp_pak_note_scan(u32 a0, u32 a1);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);
void RemoveBlit(Blit *blit);
void view_fog_get(u16 *near_clip, u16 *far_clip, u8 *red, u8 *green, u8 *blue, u8 *alpha, s32 view);
void view_fog_set(s16 near_clip, s16 far_clip, s8 red, s8 green, u8 blue, u8 alpha, s32 view);
void prompt_box_open(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, s32 (*poll)(void));
s32 osGetThreadId(OSThread *thread);   /* native/platform.c: NULL is the running thread */

#define VIEWS 4

s32 pp_pak_is_disabled(s32 port);

/* pak_is_disabled as the box polls it: called with no argument, so its port argument reads as 0 */
s32 pak_error_poll_is_disabled(void)
{
    return pp_pak_is_disabled(0);
}

/* The message box on typed flags: *flag_a and *flag_b are the two bytes prompt_box_update fills in (the caller's retry and abort flags), `poll` the
 * routine it polls (NULL: none). */
void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, PakPollFn poll)
{
    Blit *blit;
    s32 i = 0;
    u16 fog_near[VIEWS], fog_far[VIEWS];
    u8 fog_red[VIEWS], fog_green[VIEWS], fog_blue[VIEWS], fog_alpha[VIEWS];
    s8 done = 0;

    blit = pp_NewMultiBlit(0, 0, &pak_box_blit, 1);
    prompt_box_open(port, mode, 10, 10, 300, 180);
    if (nplayers > 0) {
        do {
            view_fog_get(&fog_near[array_idx(i, VIEWS)], &fog_far[i], &fog_red[i], &fog_green[i], &fog_blue[i], &fog_alpha[i], i);
            view_fog_set(1000, 999, 0, 0, 0, 255, i);
            i++;
        } while (i < nplayers);
        i = 0;
    }
    while (done == 0) {
        if (osGetThreadId(NULL) == 7) {     /* the game thread (boot_spine.c GAME_THREAD_ID) */
            pp_frame_submit_and_poll_inputs();
        }
        if (mode != 11 && mode != 12 && mode != 13 && mode != 10) {
            pp_pak_note_scan(0, 0);
        }
        pp_prompt_box_update(port, flag_a, flag_b, &done, poll);
    }
    RemoveBlit(blit);
    if (nplayers > 0) {
        do {
            view_fog_set((s16)fog_near[array_idx(i, VIEWS)], (s16)fog_far[i], (s8)fog_red[i], (s8)fog_green[i], fog_blue[i], fog_alpha[i], i);
            i++;
        } while (i < nplayers);
    }
}
