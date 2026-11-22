/*
 * ui_palette_set — emits the palette or colour load for a 2D image.
 *
 * Does nothing when img is the image already cached (0x8012E6D0). For modes 2 and 5 with pal 1 it appends a load-palette RDP command pointing at img; other
 * modes and banks are handled by further branches.
 *
 * ROM: 0x8008A148 (580 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_gfx2d.h"

void pp_ui_palette_set(const u8 *img, s32 mode, s32 pal, s32 bank);

/* a 4-byte colour as the big-endian word the RDP command carries */
static u32 colour_word(const u8 *c)
{
    return ((u32)c[0] << 24) | ((u32)c[1] << 16) | ((u32)c[2] << 8) | (u32)c[3];
}

void pp_ui_palette_set(const u8 *img, s32 mode, s32 pal, s32 bank)
{
    if (nat_map_n64(img) == nat_map_n64(ui_palette_img))
        return;
    if ((mode == 2 || mode == 5) && pal == 1) {
        gfx2d_emit(0xFD100000u, nat_map_n64(img));          /* gDPSetTextureImage: the palette's address */
        gfx2d_emit(0xE8000000u, 0x00000000u);
        gfx2d_emit(0xF5000100u, 0x07000000u);
        gfx2d_emit(0xE6000000u, 0x00000000u);
        gfx2d_emit(0xF0000000u, 0x073FC000u);               /* gDPLoadTLUT: 256 colours */
        gfx2d_emit(0xE7000000u, 0x00000000u);
    } else if (mode == 2 && pal == 0) {
        gfx2d_emit(0xFD100000u, nat_map_n64(img));
        gfx2d_emit(0xE8000000u, 0x00000000u);
        gfx2d_emit(0xF5000000u | ((u32)(256 + (bank & 15) * 16) & 0x1FFu), 0x07000000u);
        gfx2d_emit(0xE6000000u, 0x00000000u);
        gfx2d_emit(0xF0000000u, 0x0703C000u);               /* gDPLoadTLUT: 16 colours of the bank */
        gfx2d_emit(0xE7000000u, 0x00000000u);
    } else if (mode == 4 || mode == 3) {
        gfx2d_emit(0xFA000000u, colour_word(img));          /* gDPSetPrimColor */
        gfx2d_emit(0xFB000000u, colour_word(img + 4));      /* gDPSetEnvColor */
    }
    ui_palette_img = (void *)img;
}

/* ui_palette_set of the fade colour at 0x8011EACC with mode 4: the fade colour as the primitive colour (red, green, blue of unk_8011EACC and the alpha of ui_8011EACF) and the
 * word that follows it as the environment colour; the cached image is the colour's own address. */
void pp_ui_palette_fade_set(void)
{
    if (nat_map_n64(unk_8011EACC) == nat_map_n64(ui_palette_img))
        return;
    gfx2d_emit(0xFA000000u, ((u32)unk_8011EACC[0] << 24) | ((u32)unk_8011EACC[1] << 16) | ((u32)unk_8011EACC[2] << 8) | (u32)ui_8011EACF.fill_alpha);   /* gDPSetPrimColor */
    gfx2d_emit(0xFB000000u, arr_8011EAD0[0]);                                                                                                           /* gDPSetEnvColor */
    ui_palette_img = unk_8011EACC;
}

PPRet pp_thunk_ui_palette_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_palette_set(nat_bytes_view(a[0].v.i, 8), (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_ui_palette_set = { "ui_palette_set", 0x8008A148u, "iiii", 'v', 32, pp_thunk_ui_palette_set, 'g' };
