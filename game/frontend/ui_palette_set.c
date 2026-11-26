/*
 * ui_palette_set — emits the palette or colour load for a 2D image.
 *
 * Does nothing when img is the image already cached (ui_palette_img). Modes 2 and 5 with pal 1 append a load of a 256-colour palette from img, mode 2
 * with pal 0 a load of 16 colours into a bank; modes 3 and 4 set the primitive and environment colours from the two 4-byte colours at img.
 *
 * ROM: 0x8008A148 (580 bytes)
 */
#include "native/types.h"
#include "native/nat_gfx2d.h"
#include "frontend/text_native.h"

/* a 4-byte colour as the big-endian word the RDP command carries */
static u32 colour_word(const u8 *c)
{
    return ((u32)c[0] << 24) | ((u32)c[1] << 16) | ((u32)c[2] << 8) | (u32)c[3];
}

void pp_ui_palette_set(const u8 *img, s32 mode, s32 pal, s32 bank)
{
    if (img == ui_palette_img)
        return;
    if ((mode == 2 || mode == 5) && pal == 1) {
        gfx2d_emit_ptr(0xFD100000u, img);                   /* gDPSetTextureImage: the palette's address */
        gfx2d_emit(0xE8000000u, 0x00000000u);
        gfx2d_emit(0xF5000100u, 0x07000000u);
        gfx2d_emit(0xE6000000u, 0x00000000u);
        gfx2d_emit(0xF0000000u, 0x073FC000u);               /* gDPLoadTLUT: 256 colours */
        gfx2d_emit(0xE7000000u, 0x00000000u);
    } else if (mode == 2 && pal == 0) {
        gfx2d_emit_ptr(0xFD100000u, img);
        gfx2d_emit(0xE8000000u, 0x00000000u);
        gfx2d_emit(0xF5000000u | ((u32)(256 + (bank & 15) * 16) & 0x1FFu), 0x07000000u);
        gfx2d_emit(0xE6000000u, 0x00000000u);
        gfx2d_emit(0xF0000000u, 0x0703C000u);               /* gDPLoadTLUT: 16 colours of the bank */
        gfx2d_emit(0xE7000000u, 0x00000000u);
    } else if (mode == 4 || mode == 3) {
        if (img == (const u8 *)&text.color) {               /* the text colour is a number of the model (red in the top byte), not four bytes; the word after it is padding the model does not name (zero) */
            gfx2d_emit(0xFA000000u, text.color);            /* gDPSetPrimColor */
            gfx2d_emit(0xFB000000u, 0u);                    /* gDPSetEnvColor */
        } else {
            gfx2d_emit(0xFA000000u, colour_word(img));      /* gDPSetPrimColor */
            gfx2d_emit(0xFB000000u, colour_word(img + 4));  /* gDPSetEnvColor */
        }
    }
    ui_palette_img = (void *)img;
}

/* The environment colour of the fade: the original reads the four bytes after the fade colour as a colour, and they are the first word of
 * ui_word_table, the address of the port name "1" (pad_name_text), which no code changes: bytes 0x80, 0x12, 0x38, 0x40. */
#define FADE_ENV_COLOUR ((0x80u << 24) | (0x12u << 16) | (0x38u << 8) | 0x40u)

/* ui_palette_set of the fade colour with mode 4: the fade colour as the primitive colour (red, green, blue of ui_fill_rgb and the alpha of ui_fill_alpha) and the
 * word that follows it as the environment colour; the cached image is the colour's own address. */
void pp_ui_palette_fade_set(void)
{
    if ((const void *)ui_fill_rgb == ui_palette_img)
        return;
    gfx2d_emit(0xFA000000u, ((u32)ui_fill_rgb[0] << 24) | ((u32)ui_fill_rgb[1] << 16) | ((u32)ui_fill_rgb[2] << 8) | (u32)ui_fill_alpha.fill_alpha);   /* gDPSetPrimColor */
    gfx2d_emit(0xFB000000u, FADE_ENV_COLOUR);                                                                                                           /* gDPSetEnvColor */
    ui_palette_img = ui_fill_rgb;
}
