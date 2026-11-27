/*
 * tex_dl_image_get — reads the image address of a texture display list.
 *
 * Returns the image address of the first G_SETTIMG (0xFD) in a display list,
 * reading it from the second word of the command. Commands are 8 bytes; the scan
 * ends at G_ENDDL (0xDF), where it returns 0xDF, the value the original leaves
 * in its result register there (not zero).
 *
 * ROM: 0x800BDA24 (132 bytes)
 */
#include "native/types.h"
#include "dl_bytes.h"
#include "native/nat.h"
#include "native/nat_gbi.h"

/* The image of a texture display list: what the word of its first 0xFD (set texture image) command names. The ROM returns the opcode 0xDF
 * itself when the list ends before one (the register still holds it): TEX_OUTPUT_NO_IMAGE, the value whose word is 0xDF. Every other
 * command, whatever its opcode, is skipped. */
const void *tex_dl_image_get(const u8 *dl)
{
    for (;; dl += 8) {
        u8 op = dl[0];

        if (op == 253)
            return gfx_object_at(dl_be32(dl + 4));
        if (op == 223)
            return TEX_OUTPUT_NO_IMAGE;
    }
}
