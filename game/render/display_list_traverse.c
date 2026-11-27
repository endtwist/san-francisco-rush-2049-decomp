/*
 * display_list_traverse — walks an N64 display list, recursing into sub-lists.
 *
 * Reads 32-bit words from dl until the end-display-list command (0xDF). A branch/call command (0xDE) has its address resolved (segment nibble
 * cleared, or the kernel segment base added when the top byte is zero); with flags & 8 an address equal to `match` is overwritten with `replace`. A
 * call recurses unless flags & 4; a branch (word0 bit 16 set) continues at the target. A 0xE1 command whose second word is an address, followed by
 * an opcode 0x04 command, is followed when flags & 2 (continue there) or flags & 1 (recurse) and skipped otherwise. Any other command goes to the
 * callback `cb` (if nonzero), which returns its length in words, else it is skipped as two words.
 *
 * ROM: 0x800963E8 (468 bytes)
 *
 */
#include "native/types.h"
#include "dl_bytes.h"
#include "dl_view.h"

/* a command handler: gets the command's address, returns its length in words */
typedef s32 (*DlCommandFn)(u8 *command);

s32 dl_tri_winding_flip(u8 *command);

/* Walks the display list open in `list` (a window on the memory view's words, dl_view.h: the bytes the renderer draws) to its end command
 * (0xDF000000), following the lists it points to: the address words of 0xDE (call / branch) and 0xE1 + 0x04 commands name them. flags: 1 follow
 * a 0xE1 branch by recursion, 2 by continuing there, 4 do not recurse into 0xDE calls, 8 replace an address word equal to `match` by `replace`.
 * Any other command is handed to the callback `cb` (called with the command's bytes; it returns the command's length in words), or skipped as
 * two words without one. A branch moves `list` to the target; the caller closes it. */
void display_list_traverse(DlView *list, u32 match, u32 replace, s32 flags, DlCommandFn cb)
{
    u8 *dl = list->win.buf;

    while (dl_be32(dl) != 0xDF000000u) {
        u32 word = dl_be32(dl);

        if ((word & 0xFF000000u) == 0xDE000000u) {
            u32 target = dl_normalize_addr(dl_be32(dl + 4));   /* the list the command named before a replacement */

            if ((flags & 8) && target == match)
                dl_put32(dl + 4, replace);
            dl += 8;
            if (!(word & 0x00FF0000u)) {
                if (!(flags & 4)) {
                    DlView sub;

                    dl = dl_view_reopen_at(list, dl);   /* the window goes back to the view first: the sub-list may share its words */
                    dl_view_open_n64(&sub, target);
                    display_list_traverse(&sub, match, replace, flags, cb);
                    dl_view_close(&sub);
                    dl = dl_view_reopen_at(list, dl);
                }
            } else {
                dl_view_close(list);
                dl = dl_view_open_n64(list, target);
            }
        } else if ((word & 0xFF000000u) == 0xE1000000u) {
            u8 *branch = dl;

            dl += 8;
            if ((dl_be32(dl) & 0xFF000000u) == 0x04000000u) {
                dl += 8;
                if (flags & 2) {
                    u32 target = dl_normalize_addr(dl_be32(branch + 4));

                    dl_view_close(list);
                    dl = dl_view_open_n64(list, target);
                } else if (flags & 1) {
                    u32 target = dl_normalize_addr(dl_be32(branch + 4));
                    DlView sub;

                    dl = dl_view_reopen_at(list, dl);
                    dl_view_open_n64(&sub, target);
                    display_list_traverse(&sub, match, replace, flags, cb);
                    dl_view_close(&sub);
                    dl = dl_view_reopen_at(list, dl);
                }
            } else {
                dl += 8;
            }
        } else if (cb != NULL) {
            dl += (u32)cb(dl) * 4u;
        } else {
            dl += 8;
        }
    }
}
