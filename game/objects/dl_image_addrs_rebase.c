/*
 * dl_image_addrs_rebase — adds a base offset to addresses inside a display list.
 *
 * Walks the 8-byte commands from start to end. For commands whose opcode is
 * not in the skipped ranges, an opcode 0xFD (G_SETTIMG) and an opcode 0xE1
 * followed by opcode 4 get base added to the low 24 bits of their second word;
 * the top 4 bits are kept.
 *
 * ROM: 0x80096A00 (256 bytes)
 */
#include "native/nat_thunk_b6.h"

/* one display-list command: two words */
typedef struct DlCmd {
    u32 w0, w1;
} DlCmd;

void dl_image_addrs_rebase(DlCmd *start, DlCmd *end, s32 base);

/* The command after the last one is read as well (the opcode pair test looks one command ahead), so the list must have one more
 * command than [start, end). */
void dl_image_addrs_rebase(DlCmd *start, DlCmd *end, s32 base)
{
    DlCmd *gfx;

    for (gfx = start; gfx < end; gfx++) {
        u8 cmd = (u8)(gfx->w0 >> 24);

        if ((cmd & 0xC0) != 0x40 && (cmd & 0xC0) != 0x80 && (cmd < 9 || cmd >= 64) && (cmd < 192 || cmd >= 214)) {
            u8 next = (u8)(gfx[1].w0 >> 24);

            if (cmd == 0xFD || (cmd == 0xE1 && next == 4))
                gfx->w1 = (gfx->w1 & 0x0F000000u) | ((gfx->w1 + (u32)base) & 0x00FFFFFFu);
        }
    }
}
