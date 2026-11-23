/*
 * tex_dl_scroll — rewrites the tile sizes of a texture display list to scroll it.
 *
 * Rewrites the G_SETTILESIZE (0xF2) commands of a display list to scroll a
 * texture, up to the G_ENDDL. `x` and `y` replace the upper-left coordinates
 * (first word, bits 12-23 and 0-11), `right` and `bottom` the lower-right ones
 * (second word); a negative argument leaves that field alone. For each later
 * tile whose size is smaller than the first one's, x and y are halved to match
 * (the smaller levels of a mipmapped texture).
 *
 * ROM: 0x800BD104 (452 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "dl_bytes.h"
#include "thunk_words.h"

void tex_dl_scroll(u8 *commands, s32 x, s32 y, s32 right, s32 bottom);
void tex_dl_scroll_at(u32 commands, s32 x, s32 y, s32 right, s32 bottom);

/* Sets the scroll position of a texture display list: every 0xF2 (set tile size) command up to the end of the list (0xDF) gets x and y as its
 * upper-left corner (12-bit fields of the first word) and right and bottom as its lower-right (second word); a negative value leaves that field.
 * A second tile of a smaller size gets the position scaled down to match the first. */
void tex_dl_scroll(u8 *commands, s32 x, s32 y, s32 right, s32 bottom)
{
    s32 width = -1;
    s32 height = -1;

    for (;; commands += 8) {
        u8 opcode = commands[0];

        if (opcode == 242) {
            if (x >= 0) {
                s32 size = (s32)(((dl_be32(commands + 4) & 0x00FFF000u) >> 12) + 4);

                if (width < 0) {
                    width = size;
                } else {
                    while (size < width) {
                        width = width >> 1;
                        x = x >> 1;
                    }
                }
                dl_put32(commands, (dl_be32(commands) & 0xFF000FFFu) | (u32)(x << 12));
            }
            if (y >= 0) {
                s32 size = (s32)((dl_be32(commands + 4) & 0xFFFu) + 4);

                if (height < 0) {
                    height = size;
                } else {
                    while (size < height) {
                        height = height >> 1;
                        y = y >> 1;
                    }
                }
                dl_put32(commands, (dl_be32(commands) & 0xFFFFF000u) | (u32)y);
            }
            if (right >= 0)
                dl_put32(commands + 4, (dl_be32(commands + 4) & 0xFF000FFFu) | (u32)(right << 12));
            if (bottom >= 0)
                dl_put32(commands + 4, (dl_be32(commands + 4) & 0xFFFFF000u) | (u32)bottom);
        } else if (opcode == 223) {
            break;
        }
    }
}

/* tex_dl_scroll on the display list at the N64 address `commands` (a list that lives in the loaded image: its commands are copied out up to the
 * end command, scrolled, and the changed words written back); the animation records name their lists by address. */
void tex_dl_scroll_at(u32 commands, s32 x, s32 y, s32 right, s32 bottom)
{
    ThunkBytes list;

    tex_dl_scroll(thunk_dl_load(&list, commands, 8192, 0, 0), x, y, right, bottom);
    thunk_bytes_store(&list);
}

PPRet pp_thunk_tex_dl_scroll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    tex_dl_scroll_at(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_tex_dl_scroll = { "tex_dl_scroll", 0x800BD104u, "iiiii", 'v', 32, pp_thunk_tex_dl_scroll, 'g' };
