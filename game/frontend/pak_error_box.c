/*
 * pak_error_box — the modal Controller Pak message box (the error callback stored in pak_80144008.error_callback).
 *
 * pak_error_box(box, mode, a2, a3, a4, a5, a6): a2 / a3 are not used; a4 and a5 are the addresses of the two flag bytes the box fills in (the caller's retry
 * and abort bytes), a6 the address of the poll routine handed to prompt_box_update. Opens a multi-blit (the descriptor pak_box_blit) and the box
 * (prompt_box_open(box, mode, 10, 10, 300, 180)), then for each player i below nplayers saves the view's fog (view_fog_get into local arrays)
 * and hides it with view_fog_set(1000, 999, 0, 0, 0, 255, i). Until prompt_box_update sets the done flag: when the thread id is 7 the frame is submitted and the
 * inputs polled, and unless mode is 10, 11, 12 or 13 pp_pak_note_scan(0, 0) runs. Then the blit is removed and every player's view is restored
 * with the saved values.
 *
 * Native: the fog values, the done flag and the two flag bytes are locals (the flag bytes are read once and written back after the loop); the
 * blit, the view, the box and the prompt calls are direct. The poll routine of a6 is pak_is_disabled or none (poll_call).
 *
 * ROM: 0x800DE20C (584 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef NewMultiBlit
#undef RemoveBlit
#undef view_fog_get
#undef view_fog_set
#undef prompt_box_open
#undef prompt_box_update
void pp_frame_submit_and_poll_inputs(void);
void pp_pak_note_scan(u32 a0, u32 a1);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);
void RemoveBlit(Blit *blit);
void view_fog_get(u16 *near_clip, u16 *far_clip, u8 *red, u8 *green, u8 *blue, u8 *alpha, s32 view);
void view_fog_set(s16 near_clip, s16 far_clip, s8 red, s8 green, u8 blue, u8 alpha, s32 view);
void prompt_box_open(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, s32 (*poll)(void));
s32 pp_osGetThreadId(struct OSThread *thread);

void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6);
void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, u32 poll);

#define VIEWS 4

#define PAK_IS_DISABLED 0x8008A6A4u          /* the poll routine's code address in the callers' words: save/pak_is_disabled.c, the only routine any caller passes */

s32 pp_pak_is_disabled(s32 port);

static u32 poll_target;

/* the poll callback the caller passed: the only routine passed is pak_is_disabled, called with no argument (its port argument reads as 0) */
static s32 poll_call(void)
{
    if (poll_target != PAK_IS_DISABLED)
        pp_fault("pak_error_box: poll routine outside the known set", poll_target);
    return pp_pak_is_disabled(0);
}

/* The message box on typed flags: *flag_a and *flag_b are the two bytes prompt_box_update fills in (the caller's retry and abort flags), `poll` the ROM
 * address of the routine it polls. The address form below is for the callers that hold the flags as emulated words. */
void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, u32 poll)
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
            view_fog_get(&fog_near[nat_idx(i, VIEWS)], &fog_far[i], &fog_red[i], &fog_green[i], &fog_blue[i], &fog_alpha[i], i);
            view_fog_set(1000, 999, 0, 0, 0, 255, i);
            i++;
        } while (i < nplayers);
        i = 0;
    }
    poll_target = poll;
    while (done == 0) {
        if (pp_osGetThreadId(NULL) == 7) {
            pp_frame_submit_and_poll_inputs();
        }
        if (mode != 11 && mode != 12 && mode != 13 && mode != 10) {
            pp_pak_note_scan(0, 0);
        }
        pp_prompt_box_update(port, flag_a, flag_b, &done, poll != 0 ? poll_call : NULL);
    }
    RemoveBlit(blit);
    if (nplayers > 0) {
        do {
            view_fog_set((s16)fog_near[nat_idx(i, VIEWS)], (s16)fog_far[i], (s8)fog_red[i], (s8)fog_green[i], fog_blue[i], fog_alpha[i], i);
            i++;
        } while (i < nplayers);
    }
}

void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6)
{
    s8 flag_a = (s8)nt_rd8(a4), flag_b = (s8)nt_rd8(a5);

    (void)a2;
    (void)a3;
    pak_error_box_show((s32)box, mode, &flag_a, &flag_b, a6);
    nt_wr8(a4, (u8)flag_a);
    nt_wr8(a5, (u8)flag_b);
}

PPRet pp_thunk_pak_error_box(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pak_error_box(a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_pak_error_box = { "pak_error_box", 0x800DE20Cu, "iiiiiii", 'v', 32, pp_thunk_pak_error_box, 'h' };
