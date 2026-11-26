/*
 * tex_anim_update — per-frame palette and texture animation update.
 *
 * Per-frame update of the track's texture animations. The track number is the s8 track_index. It returns at once when gstate & 8 is set and the
 * track-animation override flag is zero. First the palette animations (records of tex_anim_table[track], ended by a null owner), each with a
 * countdown that is refilled when it runs out. Actions: 0 and 1 rotate the palette entries first..last up or down by one; 2 and 3 swap or rotate
 * blocks of entries; 4, 5 and 6 cycle three fixed palette entries through three colour states with different delays; 7 and 8 light up a row of
 * entries step by step; 9 and 10 move the first/last field and scroll the texture's display list in x or y with tex_dl_scroll. Then the object
 * animations (records of tex_flipbook_table[track], ended by a zero count): when the delay has run out, the frame index steps up or down (wrapping)
 * and the object's image address is set from the frame table, with tex_dl_set_image, or its commands pointer when flag 0x8000000 is set. Records
 * using the static frame table are skipped when that flag is zero and the track number is 0 to 5.
 *
 * The tables are the typed records: the rows (TexAnimRow) and sequences (TexSequence) of the track, each the object at its
 * address, the items of a sequence (TexItem) and the textures they name (NlTexture, the loader's bank entry). A row's palette is the 16-bit
 * big-endian colours of a texture image at the address of its data word (the renderer reads them there); a row of kind 9 or 10 names a display
 * list by address, which tex_dl_scroll_at changes in place. A texture whose flags have bit 27 shows the sequence's frame through its image pointer;
 * any other has its display list's image command set to the frame (tex_dl_set_image_at).
 *
 * ROM: 0x800BD2C8 (1884 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_table.h"
#include "native/nat_gbi.h"

void tex_dl_scroll_at(u32 commands, s32 x, s32 y, s32 right, s32 bottom);   /* render/tex_dl_scroll.c */
void tex_dl_set_image_at(u32 addr, u32 value);                                /* render/tex_dl_set_image.c */

/* the track's rows and sequences are records of the game's data, each the typed object at its address (the same object every time) */
#define TEX_ANIM_ROW_N64 20u
#define TEX_SEQUENCE_N64 20u
#define TEX_ITEM_N64 12u

/* row k of the list at `first` */
static inline TexAnimRow *tex_anim_row(u32 first, s32 k)
{
    return (TexAnimRow *)nat_obj_at(NAT_SID_TexAnimRow, first + (u32)k * TEX_ANIM_ROW_N64);
}

/* sequence k of the list at `first` */
static inline TexSequence *tex_sequence(u32 first, s32 k)
{
    return (TexSequence *)nat_obj_at(NAT_SID_TexSequence, first + (u32)k * TEX_SEQUENCE_N64);
}

/* item i of a sequence */
static inline TexItem *tex_sequence_item(const TexSequence *seq, s32 i)
{
    return NAT_TABLE_RECORD(TexItem, seq->items, i, TEX_ITEM_N64);
}

#define FLIPBOOK_IMAGE 134217728u    /* texture flags bit 27: the sequence's frames replace the texture's image pointer */
#define STATIC_FRAMES static_flipbook_frames   /* the static frame table the first six tracks use (a sequence's items can be it) */

/* entry i of the palette at `palette` (16-bit big-endian colours of the texture image) */
static u16 palette_get(u32 palette, s32 i)
{
    return nt_rd16(palette + (u32)i * 2u);
}

static void palette_set(u32 palette, s32 i, u16 colour)
{
    nt_wr16(palette + (u32)i * 2u, colour);
}

/* Rotates, swaps and recolours the palette entries of the track's palette animations whose delay has run out, then steps the object animations
 * (frame index, and the object's commands or image). */
void tex_anim_update(void)
{
    u32 first_row, first_seq;
    TexAnimRow *pa;
    TexSequence *oa;
    u16 saved;
    s32 i, k;
    s32 offset;

    if ((gstate & 8) && !expansion_pak)
        return;
    first_row = NAT_AT(tex_anim_table, track_index).row;
    if (first_row && tex_anim_row(first_row, 0)->name != NULL) {
        k = 0;
        do {
            pa = tex_anim_row(first_row, k);
            pa->time = pa->time - tick_dt;
            if (!(pa->time > 0.0f)) {
                u32 palette = pa->data;

                pa->time = pa->time + (f32)pa->ticks * 0.0333333f;
                switch ((s32)(u8)pa->kind) {
                case 0:
                    i = pa->last;
                    saved = palette_get(palette, i);
                    for (i--; i >= pa->first; i--)
                        palette_set(palette, i + 1, palette_get(palette, i));
                    palette_set(palette, pa->first, saved);
                    break;
                case 1:
                    i = pa->first;
                    saved = palette_get(palette, i);
                    for (i++; i <= pa->last; i++)
                        palette_set(palette, i - 1, palette_get(palette, i));
                    palette_set(palette, pa->last, saved);
                    break;
                case 2:
                    offset = pa->last - pa->first + pa->step + 1;
                    for (i = pa->first; i <= pa->last; i++) {
                        saved = palette_get(palette, i);
                        palette_set(palette, i, palette_get(palette, i + offset));
                        palette_set(palette, i + offset, saved);
                    }
                    break;
                case 3:
                    offset = pa->last - pa->first + pa->step + 1;
                    for (i = pa->first; i <= pa->last; i++) {
                        saved = palette_get(palette, i);
                        palette_set(palette, i, palette_get(palette, i + offset));
                        palette_set(palette, i + offset, palette_get(palette, i + offset + offset));
                        palette_set(palette, i + offset + offset, saved);
                    }
                    break;
                case 6:
                    palette_set(palette, pa->first + 2, 1985);
                    palette_set(palette, pa->first + 1, 10561);
                    palette_set(palette, pa->first, 10241);
                    pa->kind = 5;
                    pa->time = 10.0f;
                    break;
                case 5:
                    palette_set(palette, pa->first + 2, 321);
                    palette_set(palette, pa->first + 1, 65473);
                    palette_set(palette, pa->first, 10241);
                    pa->kind = 4;
                    pa->time = 0.5f;
                    break;
                case 4:
                    palette_set(palette, pa->first + 2, 321);
                    palette_set(palette, pa->first + 1, 10561);
                    palette_set(palette, pa->first, 63489);
                    pa->kind = 6;
                    pa->time = 10.5f;
                    break;
                case 7:
                    if (pa->step < 10) {
                        palette_set(palette, pa->step, 61441);
                    } else if (pa->step >= 21) {
                        for (i = 0; i < 10; i++)
                            palette_set(palette, i, 12421);
                        pa->step = -1;
                    }
                    pa->step = (s8)(pa->step + 1);
                    break;
                case 8:
                    if (pa->step == 0) {
                        palette_set(palette, pa->step + 7, 52851);
                    } else if (pa->step < 8) {
                        palette_set(palette, pa->step - 1, 61761);
                        palette_set(palette, pa->step + 7, 52851);
                    } else if (pa->step >= 23) {
                        for (i = 0; i < 7; i++) {
                            palette_set(palette, i, 12289);
                            palette_set(palette, i + 7, 4229);
                        }
                        palette_set(palette, 14, 4229);
                        pa->step = -1;
                    }
                    pa->step = (s8)(pa->step + 1);
                    break;
                case 9:
                    pa->first = (s16)(pa->first + pa->step * frame_ticks);
                    if (pa->first < 0)
                        pa->first = (s16)(pa->first + pa->last);
                    else if (pa->first >= pa->last)
                        pa->first = (s16)(pa->first - pa->last);
                    tex_dl_scroll_at(palette, pa->first >> 2, -1, -1, -1);
                    break;
                case 10:
                    pa->first = (s16)(pa->first + pa->step * frame_ticks);
                    if (pa->first < 0)
                        pa->first = (s16)(pa->first + pa->last);
                    else if (pa->first >= pa->last)
                        pa->first = (s16)(pa->first - pa->last);
                    tex_dl_scroll_at(palette, -1, pa->first >> 2, -1, -1);
                    break;
                }
            }
            k++;
        } while (tex_anim_row(first_row, k)->name != NULL);
    }
    first_seq = NAT_AT(tex_flipbook_table, track_index).sequence;
    if (first_seq && tex_sequence(first_seq, 0)->count != 0) {
        k = 0;
        do {
            oa = tex_sequence(first_seq, k);
            if (!(!expansion_pak && track_index >= 0 && track_index < 6 && nat_map_n64(oa->items) == nat_map_n64(&STATIC_FRAMES[0]))) {
                oa->time = oa->time - tick_dt;
                if (oa->time <= 0.0f) {
                    NlTexture *texture;
                    u32 frame;

                    oa->time = oa->default_time;
                    if (oa->direction) {
                        oa->current = (s16)(oa->current + 1);
                        if (oa->current >= oa->count)
                            oa->current = 0;
                    } else {
                        oa->current = (s16)(oa->current - 1);
                        if (oa->current < 0)
                            oa->current = (s16)(oa->count - 1);
                    }
                    texture = (NlTexture *)nat_map_host(tex_sequence_item(oa, oa->maximum)->resource);
                    frame = tex_sequence_item(oa, oa->current)->output;
                    if (texture->flags & FLIPBOOK_IMAGE)
                        texture->image = (u8 *)gfx_object_at(frame);
                    else
                        tex_dl_set_image_at(gfx_address_of(texture->image), frame);
                }
            }
            k++;
        } while (tex_sequence(first_seq, k)->count != 0);
    }
}
