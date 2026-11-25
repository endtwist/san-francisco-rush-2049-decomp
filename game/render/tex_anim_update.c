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
 * The rows and sequences are the TexAnimRow and TexSequence records tex_anim_init made at the addresses of the track data's lists (20 bytes
 * apart; a list ends at a row with no name or a sequence with no frames), the frames TexItem records (the texture they name and its output word:
 * an image address or the image command's value). The textures are bank entries outside the model: their data word (+0x18) and flags word
 * (+0x1C) are read and written by address (nat_peek_u32 / nat_poke_u32), as tex_anim_init reads them. The palette and the display list of a row
 * are the addresses in its data word (the palette's entries are read and written in place; the list goes to tex_dl_scroll_at).
 *
 * ROM: 0x800BD2C8 (1884 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"

void tex_dl_scroll_at(u32 commands, s32 x, s32 y, s32 right, s32 bottom);   /* render/tex_dl_scroll.c */
void tex_dl_set_image_at(u32 addr, u32 value);                                /* render/tex_dl_set_image.c */

#define ROW_SIZE 20u     /* a palette animation row of tex_anim_table[track] (TexAnimRow) */
#define SEQ_SIZE 20u     /* a flipbook sequence of tex_flipbook_table[track] (TexSequence) */
#define ITEM_SIZE 12u    /* a frame of a sequence (TexItem) */

/* record k of a list of `size`-byte records of type `sid` from address `first`: the record tex_anim_init made there (the object at the address) */
static void *list_record(s32 sid, u32 first, s32 k, u32 size)
{
    return nat_obj_at(sid, first + (u32)k * size);
}

#define STATIC_FRAMES static_flipbook_frames   /* the static frame table the first six tracks use (the animation records hold its address) */

/* Rotates, swaps and recolours the palette entries of the track's palette animations whose delay has run out, then steps the object animations
 * (frame index, and the object's commands or image). */
void tex_anim_update(void)
{
    TexAnimRow *pa;
    TexSequence *oa;
    u32 first;
    s32 k;
    u16 saved;
    s32 i;
    s32 offset;

    if ((gstate & 8) && !expansion_pak)
        return;
    first = NAT_AT(tex_anim_table, track_index).row;
    k = 0;
    pa = first != 0 ? (TexAnimRow *)list_record(NAT_SID_TexAnimRow, first, k, ROW_SIZE) : NULL;
    if (pa != NULL && pa->name != NULL) {
        do {
            pa->time = pa->time - tick_dt;
            if (!(pa->time > 0.0f)) {
                u16 *palette = (u16 *)nat_map_host(pa->data);

                pa->time = pa->time + (f32)pa->ticks * 0.0333333f;
                switch ((s32)(u8)pa->kind) {
                case 0:
                    i = pa->last;
                    saved = palette[i];
                    for (i--; i >= pa->first; i--)
                        palette[i + 1] = palette[i];
                    palette[pa->first] = saved;
                    break;
                case 1:
                    i = pa->first;
                    saved = palette[i];
                    for (i++; i <= pa->last; i++)
                        palette[i - 1] = palette[i];
                    palette[pa->last] = saved;
                    break;
                case 2:
                    offset = pa->last - pa->first + pa->step + 1;
                    for (i = pa->first; i <= pa->last; i++) {
                        saved = palette[i];
                        palette[i] = palette[i + offset];
                        palette[i + offset] = saved;
                    }
                    break;
                case 3:
                    offset = pa->last - pa->first + pa->step + 1;
                    for (i = pa->first; i <= pa->last; i++) {
                        saved = palette[i];
                        palette[i] = palette[i + offset];
                        palette[i + offset] = palette[i + offset + offset];
                        palette[i + offset + offset] = saved;
                    }
                    break;
                case 6:
                    palette[pa->first + 2] = 1985;
                    palette[pa->first + 1] = 10561;
                    palette[pa->first] = 10241;
                    pa->kind = 5;
                    pa->time = 10.0f;
                    break;
                case 5:
                    palette[pa->first + 2] = 321;
                    palette[pa->first + 1] = 65473;
                    palette[pa->first] = 10241;
                    pa->kind = 4;
                    pa->time = 0.5f;
                    break;
                case 4:
                    palette[pa->first + 2] = 321;
                    palette[pa->first + 1] = 10561;
                    palette[pa->first] = 63489;
                    pa->kind = 6;
                    pa->time = 10.5f;
                    break;
                case 7:
                    if (pa->step < 10) {
                        palette[pa->step] = 61441;
                    } else if (pa->step >= 21) {
                        for (i = 0; i < 10; i++)
                            palette[i] = 12421;
                        pa->step = -1;
                    }
                    pa->step = (s8)(pa->step + 1);
                    break;
                case 8:
                    if (pa->step == 0) {
                        palette[pa->step + 7] = 52851;
                    } else if (pa->step < 8) {
                        palette[pa->step - 1] = 61761;
                        palette[pa->step + 7] = 52851;
                    } else if (pa->step >= 23) {
                        for (i = 0; i < 7; i++) {
                            palette[i] = 12289;
                            palette[i + 7] = 4229;
                        }
                        palette[14] = 4229;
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
                    tex_dl_scroll_at(pa->data, pa->first >> 2, -1, -1, -1);
                    break;
                case 10:
                    pa->first = (s16)(pa->first + pa->step * frame_ticks);
                    if (pa->first < 0)
                        pa->first = (s16)(pa->first + pa->last);
                    else if (pa->first >= pa->last)
                        pa->first = (s16)(pa->first - pa->last);
                    tex_dl_scroll_at(pa->data, -1, pa->first >> 2, -1, -1);
                    break;
                }
            }
            pa = (TexAnimRow *)list_record(NAT_SID_TexAnimRow, first, ++k, ROW_SIZE);
        } while (pa->name != NULL);
    }
    first = NAT_AT(tex_flipbook_table, track_index).sequence;
    k = 0;
    oa = first != 0 ? (TexSequence *)list_record(NAT_SID_TexSequence, first, k, SEQ_SIZE) : NULL;
    if (oa != NULL && oa->count != 0) {
        do {
            u32 items = nat_map_n64(oa->items);   /* the frame list's address: TexItem records 12 bytes apart */

            if (!(!expansion_pak && track_index >= 0 && track_index < 6 && items == nat_map_n64(&STATIC_FRAMES[0]))) {
                oa->time = oa->time - tick_dt;
                if (oa->time <= 0.0f) {
                    u32 texture;
                    const TexItem *frame;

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
                    /* the texture of frame `maximum` (the one the sequence changes) takes the output of the current frame: its image pointer when
                     * bit 27 of its flags is set, else the image command of its display list */
                    texture = ((const TexItem *)list_record(NAT_SID_TexItem, items, oa->maximum, ITEM_SIZE))->resource;
                    frame = (const TexItem *)list_record(NAT_SID_TexItem, items, oa->current, ITEM_SIZE);
                    if (nat_peek_u32(texture + 28) & 134217728)
                        nat_poke_u32(texture + 24, frame->output);
                    else
                        tex_dl_set_image_at(nat_peek_u32(texture + 24), frame->output);
                }
            }
            oa = (TexSequence *)list_record(NAT_SID_TexSequence, first, ++k, SEQ_SIZE);
        } while (oa->count != 0);
    }
}
