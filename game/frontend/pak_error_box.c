/*
 * pak_error_box — the modal Controller Pak message box (the error callback stored in pak_80144008.error_callback).
 *
 * pak_error_box(box, mode, a2, a3, a4, a5, a6): a2 / a3 are not used (the unconverted port stores them in its caller's argument slots, which
 * the replay compares); a4, a5, a6 are the pad, edge and poll words handed to prompt_box_update. Opens a multi-blit (NewMultiBlit(0, 0,
 * 0x80116DBC, 1)) and the box (prompt_box_open(box, mode, 10, 10, 300, 180)), then for each player i below nplayers saves the view's fog
 * (view_fog_get into six arrays: halfwords 0x88 / 0x80, bytes 0x7C / 0x78 / 0x74 / 0x70 of the frame) and hides it with view_fog_set(1000,
 * 999, 0, 0, 0, 255, i). Until prompt_box_update sets the done byte (frame +0x97): when the thread id is 7 the frame is submitted and the
 * inputs polled, and unless mode is 10, 11, 12 or 13 pp_pak_note_scan(0, 0) runs. Then the blit is removed and every player's view is restored
 * with the saved values.
 *
 * Native: the frame cells (0x98 bytes) are the arrays the registry callees write and the done byte prompt_box_update sets; the blit handle is
 * a local. Everything else is a registry call (platform, UI and view functions).
 *
 * ROM: 0x800DE20C (584 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
void pp_frame_submit_and_poll_inputs(void);
void pp_pak_note_scan(u32 a0, u32 a1);

void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6);

#define FSIZE 0x98u

static u32 frame_n64(u32 off)
{
    return nat_map_n64(NAT_FRAME_SLOT(FSIZE, off & ~3u)) + (off & 3u);
}

static u32 frame_u8(u32 off)
{
    return (*NAT_FRAME_SLOT(FSIZE, off & ~3u) >> (24 - 8 * (off & 3u))) & 0xFFu;
}

static s32 frame_s16(u32 off)
{
    return (s16)((*NAT_FRAME_SLOT(FSIZE, off & ~3u) >> (16 - 16 * ((off >> 1) & 1u))) & 0xFFFFu);
}

void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6)
{
    s32 blit;
    s32 i = 0;
    u32 *done = NAT_FRAME_SLOT(FSIZE, 0x94);

    /* the caller's argument slots the unconverted port wrote (compared by the replay) */
    *NAT_FRAME_SLOT(FSIZE, 0x98) = box;
    *NAT_FRAME_SLOT(FSIZE, 0xA0) = a2;
    *NAT_FRAME_SLOT(FSIZE, 0xA4) = a3;
    *done &= ~0xFFu;
    blit = NewMultiBlit(0, 0, 0x80116DBCu, 1);
    prompt_box_open(box, (u32)mode, 10, 10, 300, 180);
    if (nplayers > 0) {
        do {
            view_fog_get(frame_n64(0x88 + 2 * (u32)i), frame_n64(0x80 + 2 * (u32)i), frame_n64(0x7C + (u32)i), frame_n64(0x78 + (u32)i),
                         frame_n64(0x74 + (u32)i), frame_n64(0x70 + (u32)i), (u32)i);
            view_fog_set(1000, 999, 0, 0, 0, 255, (u32)i);
            i++;
        } while (i < nplayers);
        i = 0;
    }
    while ((s8)(*done & 0xFFu) == 0) {
        if (osGetThreadId(0) == 7) {
            pp_frame_submit_and_poll_inputs();
        }
        if (mode != 11 && mode != 12 && mode != 13 && mode != 10) {
            pp_pak_note_scan(0, 0);
        }
        prompt_box_update(box, a4, a5, frame_n64(0x97), a6);
    }
    RemoveBlit((u32)blit);
    if (nplayers > 0) {
        do {
            view_fog_set((u32)frame_s16(0x88 + 2 * (u32)i), (u32)frame_s16(0x80 + 2 * (u32)i), frame_u8(0x7C + (u32)i), frame_u8(0x78 + (u32)i),
                         frame_u8(0x74 + (u32)i), frame_u8(0x70 + (u32)i), (u32)i);
            i++;
        } while (i < nplayers);
    }
}

PPRet pp_thunk_pak_error_box(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pak_error_box(a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_pak_error_box = { "pak_error_box", 0x800DE20Cu, "iiiiiii", 'v', 32, pp_thunk_pak_error_box, 'h' };
