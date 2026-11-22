/*
 * display_list_traverse — walks an N64 display list, recursing into sub-lists.
 *
 * Reads 32-bit words from dl until the end-display-list command (0xDF). A
 * branch/call command (0xDE) has its address resolved (segment nibble cleared,
 * or 0x80000000 added when the top byte is zero); with flags & 8 an address equal
 * to `match` is overwritten with `replace`. A call recurses unless flags & 4;
 * a branch (word0 bit 16 set) continues at the target. A 0xE1 command whose
 * second word is an address, followed by an opcode 0x04 command, is followed
 * when flags & 2 (continue there) or flags & 1 (recurse) and skipped otherwise.
 * Any other command goes to the callback `cb` (if nonzero), which returns its
 * length in words, else it is skipped as two words.
 *
 * ROM: 0x800963E8 (468 bytes)
 
 *
 * dc-direct: 0x8008AD6C=render/dl_tri_winding_flip.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "dl_bytes.h"
#include "thunk_words.h"
#include "rom_calls.h"
#undef display_list_traverse   /* rom_calls.h names the registry call; this file defines the function */

/* a command handler: gets the command's address, returns its length in words */
typedef s32 (*DlCommandFn)(u8 *command);

s32 dl_tri_winding_flip(u8 *command);
void display_list_traverse(u8 *dl, u32 match, u32 replace, s32 flags, DlCommandFn cb);

/* Walks a display list (a byte command buffer, big-endian words) to its end command (0xDF000000), following the lists it points to: the address
 * words of 0xDE (call / branch) and 0xE1 + 0x04 commands are N64 address words and are resolved through the address map. flags: 1 follow a 0xE1
 * branch by recursion, 2 by continuing there, 4 do not recurse into 0xDE calls, 8 replace an address word equal to `match` by `replace`. Any
 * other command is handed to the callback `cb` (called with the command's address; it returns the command's length in
 * words), or skipped as two words without one. */
void display_list_traverse(u8 *dl, u32 match, u32 replace, s32 flags, DlCommandFn cb)
{
    while (dl_be32(dl) != 0xDF000000u) {
        u32 word = dl_be32(dl);

        if ((word & 0xFF000000u) == 0xDE000000u) {
            u32 addr = dl_normalize_addr(dl_be32(dl + 4));

            if ((flags & 8) && addr == match)
                dl_put32(dl + 4, replace);
            dl += 8;
            if (!(word & 0x00FF0000u)) {
                if (!(flags & 4))
                    display_list_traverse((u8 *)nat_map_host(addr), match, replace, flags, cb);
            } else {
                dl = (u8 *)nat_map_host(addr);
            }
        } else if ((word & 0xFF000000u) == 0xE1000000u) {
            u32 addr = dl_normalize_addr(dl_be32(dl + 4));

            dl += 8;
            if ((dl_be32(dl) & 0xFF000000u) == 0x04000000u) {
                dl += 8;
                if (flags & 2)
                    dl = (u8 *)nat_map_host(addr);
                else if (flags & 1)
                    display_list_traverse((u8 *)nat_map_host(addr), match, replace, flags, cb);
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

/* The lists a call walks are byte buffers of the loaders (big-endian words) that the native state holds as scattered members. The thunk gives
 * the call one contiguous window of THUNK_DL_BYTES from the list's address, registered at its N64 address so that the address words of the
 * lists inside it (nested calls and branches, the callback's argument) map to and from window bytes; the last command of the window is an end
 * command. The words the call changed are written back. */
#define THUNK_DL_BYTES 4096u

/* thunk side: the handler a code address of a recorded call names (the only one the game passes is dl_tri_winding_flip) */
static DlCommandFn command_fn(u32 code)
{
    if (code == 0)
        return NULL;
    if (code == 0x8008AD6Cu)
        return dl_tri_winding_flip;
    pp_fault("display_list_traverse: unknown command handler", code);
    return NULL;
}

PPRet pp_thunk_display_list_traverse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkBytes list;
    u8 *dl = thunk_bytes_load(&list, a[0].v.i, THUNK_DL_BYTES + 8);

    dl_put32(dl + THUNK_DL_BYTES, 0xDF000000u);
    dl_put32(dl + THUNK_DL_BYTES + 4, 0);
    memcpy(list.orig + THUNK_DL_BYTES, dl + THUNK_DL_BYTES, 8);
    nat_foreign_add(list.n64, list.n, dl, list.n, 0, 0, "display list window");
    display_list_traverse(dl, a[1].v.i, a[2].v.i, (s32)a[3].v.i, command_fn(a[4].v.i));
    nat_foreign_remove(dl);
    thunk_bytes_store(&list);
    return r;
}
const PPPortInfo pp_info_display_list_traverse = { "display_list_traverse", 0x800963E8u, "iiiii", 'v', 32, pp_thunk_display_list_traverse, 'g' };
