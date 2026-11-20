/*
 * dl_tri_winding_flip — display-list callback that reverses triangle winding.
 *
 * For a one-triangle command (0x05) it swaps the two low vertex-index bytes of
 * the first word; for the 0x06 and 0x07 commands it swaps them in both words.
 * Returns 2, the command length in words, as display_list_traverse expects.
 *
 * ROM: 0x8008AD6C (164 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "dl_bytes.h"
#include "thunk_words.h"

s32 dl_tri_winding_flip(u8 *command);

/* Swaps the two low bytes of the first word of a triangle command (opcode 5), and of both words of opcodes 6 and 7, in place. Returns the command
 * length in words (always 2). */
s32 dl_tri_winding_flip(u8 *command)
{
    u8 opcode = command[0];

    if (opcode == 5) {
        u8 low = command[2];

        command[2] = command[3];
        command[3] = low;
    } else if (opcode == 7 || opcode == 6) {
        u8 low = command[2];

        command[2] = command[3];
        command[3] = low;
        low = command[6];
        command[6] = command[7];
        command[7] = low;
    }
    return 2;
}

PPRet pp_thunk_dl_tri_winding_flip(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkBytes command;

    r.i = (u32)dl_tri_winding_flip(thunk_bytes_load(&command, a[0].v.i, 8));
    thunk_bytes_store(&command);
    return r;
}
const PPPortInfo pp_info_dl_tri_winding_flip = { "dl_tri_winding_flip", 0x8008AD6Cu, "i", 'i', 32, pp_thunk_dl_tri_winding_flip, 'g' };
