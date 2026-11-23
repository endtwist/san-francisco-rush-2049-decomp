/*
 * tex_dl_set_image — sets the image address of a texture display list.
 *
 * Stores `value` as the image address (second word) of the first G_SETTIMG
 * (0xFD) in a display list. Commands are 8 bytes; the scan stops at G_ENDDL
 * (0xDF) without writing anything.
 *
 * Native: the display list is an array of GfxCmd (nat_gfx.h) and the stored value the address word of the image; the harness thunk copies the
 * commands out of the image up to the first set-image or end command and writes the changed word back (a display list is a byte command
 * buffer, not model state).
 *
 * ROM: 0x800BD080 (132 bytes)
 */
#include "pp_rt.h"
#include "native/nat_gfx.h"
#include "native/types.h"
#include "native/nat.h"

void tex_dl_set_image(GfxCmd *dl, u32 value);
void tex_dl_set_image_at(u32 addr, u32 value);

/* tex_dl_set_image @ 0x800BD080 */
void tex_dl_set_image(GfxCmd *dl, u32 value)
{
    /* every other opcode is skipped (the original lists the classes it skips, none of which contains 0xFD or 0xDF) */
    for (;; dl++) {
        u8 op = (u8)((dl->w0 & 4278190080u) >> 24);

        if (op == 253) {
            dl->w1 = value;
            return;
        }
        if (op == 223)
            return;
    }
}

/* a word of the image: RDRAM through the state, the caller's emulated frame through its cell */
static u32 peek_word(u32 n64)
{
    return n64 >= 0x80800000u ? *nat_cell(n64) : nat_peek_u32(n64);
}

/* tex_dl_set_image on the display list at the N64 address `addr` (a list that lives in the loaded image: the commands up to the first G_SETTIMG /
 * G_ENDDL are copied out, the function runs, and the word it changed is written back); the animation records name their lists by address. */
void tex_dl_set_image_at(u32 addr, u32 value)
{
    static GfxCmd buf[NAT_GFX_SPAN + 1];
    u32 n;

    for (n = 0; n < NAT_GFX_SPAN; n++) {
        u8 op;

        buf[n].w0 = peek_word(addr + 8 * n);
        buf[n].w1 = peek_word(addr + 8 * n + 4);
        op = (u8)(buf[n].w0 >> 24);
        if (op == 253 || op == 223)
            break;
    }
    if (n == NAT_GFX_SPAN)
        buf[n].w0 = 223u << 24;
    tex_dl_set_image(buf, value);
    if (n < NAT_GFX_SPAN && (buf[n].w0 >> 24) == 253)
        nat_poke_u32(addr + 8 * n + 4, buf[n].w1);
}

PPRet pp_thunk_tex_dl_set_image(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    tex_dl_set_image_at(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_tex_dl_set_image = { "tex_dl_set_image", 0x800BD080u, "ii", 'v', 32, pp_thunk_tex_dl_set_image, 'g' };
