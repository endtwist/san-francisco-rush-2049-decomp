/*
 * tex_dl_set_image — sets the image address of a texture display list.
 *
 * Stores `value` as the image address (second word) of the first G_SETTIMG (0xFD) in a display list. Commands are 8 bytes; the scan stops at
 * G_ENDDL (0xDF) without writing anything. The display list is its byte command buffer (big-endian words, dl_bytes.h) and the stored value the
 * address word of the image.
 *
 * ROM: 0x800BD080 (132 bytes)
 */
#include "native/types.h"
#include "dl_bytes.h"

void tex_dl_set_image(u8 *dl, u32 value)
{
    /* every other opcode is skipped (the original lists the classes it skips, none of which contains 0xFD or 0xDF) */
    for (;; dl += 8) {
        u8 op = dl[0];

        if (op == 253) {
            dl_put32(dl + 4, value);
            return;
        }
        if (op == 223)
            return;
    }
}
