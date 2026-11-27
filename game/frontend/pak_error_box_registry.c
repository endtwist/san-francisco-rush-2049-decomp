/*
 * pak_error_box_registry — the registry form of pak_error_box for the diffcheck harness (not part of the game library).
 *
 * pak_error_box(port, mode, unused_2, unused_3, retry_addr, abort_addr, poll) is the form of the original's callback word: retry_addr and abort_addr
 * are the addresses of the two flag bytes and poll the code address of the routine the box polls (pak_is_disabled, the only one any caller passes,
 * or 0). The game calls pak_error_box_show (frontend/pak_error_box.c) on typed flags and a function pointer.
 *
 * ROM: 0x800DE20C (584 bytes)  pak_error_box
 */
#include <string.h>
#include "native/types.h"
#include "native/nat_thunk.h"
#include "save/pak_note_cb.h"

#define PAK_IS_DISABLED_ROM 0x8008A6A4u   /* ROM: pak_is_disabled, the poll routine's code address in the callers' words */

void pak_error_box(u32 port, s32 mode, u32 unused_2, u32 unused_3, u32 retry_addr, u32 abort_addr, u32 poll)
{
    s8 flag_a = (s8)nt_rd8(retry_addr), flag_b = (s8)nt_rd8(abort_addr);

    (void)unused_2;
    (void)unused_3;
    if (poll != 0 && poll != PAK_IS_DISABLED_ROM)
        pp_fault("pak_error_box: poll routine outside the known set", poll);
    pak_error_box_show((s32)port, mode, &flag_a, &flag_b, poll != 0 ? pak_error_poll_is_disabled : NULL);
    nt_wr8(retry_addr, (u8)flag_a);
    nt_wr8(abort_addr, (u8)flag_b);
}

PPRet pp_thunk_pak_error_box(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pak_error_box(a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_pak_error_box = { "pak_error_box", 0x800DE20Cu, "iiiiiii", 'v', 32, pp_thunk_pak_error_box, 'h' };
