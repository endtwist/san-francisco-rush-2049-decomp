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
#include "pp_rt.h"
#include "native/nat.h"
#include "dl_bytes.h"
#include "thunk_words.h"

u32 tex_dl_image_get(const u8 *dl);

/* The image address word of a texture display list: the word of its first 0xFD (set texture image) command. The ROM returns the opcode 0xDF
 * itself when the list ends before one (the register still holds it). */
u32 tex_dl_image_get(const u8 *dl)
{
    for (;; dl += 8) {
        u8 op = dl[0];

        if ((op & 192) == 64 || (op & 192) == 128 || (op >= 9 && op < 64) || (op >= 192 && op < 214))
            continue;
        if (op == 253)
            return dl_be32(dl + 4);
        if (op == 223)
            return op;
    }
}

PPRet pp_thunk_tex_dl_image_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkBytes list;

    r.i = tex_dl_image_get(thunk_dl_load(&list, a[0].v.i, 8192, 1, 0));
    thunk_bytes_store(&list);
    return r;
}
const PPPortInfo pp_info_tex_dl_image_get = { "tex_dl_image_get", 0x800BDA24u, "i", 'i', 32, pp_thunk_tex_dl_image_get, 'o' };
