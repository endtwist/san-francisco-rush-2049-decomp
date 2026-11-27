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
#include "native/nat.h"
#include "thunk_words.h"

/* a command handler: gets the command's address, returns its length in words */
typedef s32 (*DlCommandFn)(u8 *command);

s32 dl_tri_winding_flip(u8 *command);

/* Walks the display list at N64 address `dl` (big-endian command words) to its end command (0xDF000000), following the lists it points to: the
 * address words of 0xDE (call / branch) and 0xE1 + 0x04 commands are N64 address words. flags: 1 follow a 0xE1 branch by recursion, 2 by continuing
 * there, 4 do not recurse into 0xDE calls, 8 replace an address word equal to `match` by `replace`. Any other command is handed to the callback `cb`
 * (called with the command's bytes; it returns the command's length in words), or skipped as two words without one.
 * The lists are words of the memory view (the bytes the renderer draws, see res_slot_fixup.c): the walk reads them by address, and the callback runs
 * on a window of the command (thunk_bytes_load) whose changed words go back to the view. */
void display_list_traverse(u32 dl, u32 match, u32 replace, s32 flags, DlCommandFn cb)
{
    while (thunk_bytes_word(dl) != 0xDF000000u) {
        u32 word = thunk_bytes_word(dl);

        if ((word & 0xFF000000u) == 0xDE000000u) {
            u32 addr = dl_normalize_addr(thunk_bytes_word(dl + 4));

            if ((flags & 8) && addr == match) {
                ThunkBytes w1;

                dl_put32(thunk_bytes_load(&w1, dl + 4, 4), replace);
                thunk_bytes_store(&w1);
            }
            dl += 8;
            if (!(word & 0x00FF0000u)) {
                if (!(flags & 4))
                    display_list_traverse(addr, match, replace, flags, cb);
            } else {
                dl = addr;
            }
        } else if ((word & 0xFF000000u) == 0xE1000000u) {
            u32 addr = dl_normalize_addr(thunk_bytes_word(dl + 4));

            dl += 8;
            if ((thunk_bytes_word(dl) & 0xFF000000u) == 0x04000000u) {
                dl += 8;
                if (flags & 2)
                    dl = addr;
                else if (flags & 1)
                    display_list_traverse(addr, match, replace, flags, cb);
            } else {
                dl += 8;
            }
        } else if (cb != NULL) {
            ThunkBytes command;
            s32 words = cb(thunk_bytes_load(&command, dl, 8));

            thunk_bytes_store(&command);
            dl += (u32)words * 4u;
        } else {
            dl += 8;
        }
    }
}
