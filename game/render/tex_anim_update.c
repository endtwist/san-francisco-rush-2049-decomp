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
 * The animation tables belong to the resource loaders (they own the arrays and register them with nat_foreign_add); the records here are native
 * structs, fields in host order. The u32 words are handles to other loader objects (a palette, a display list, a frame table, a texture): they are
 * resolved with nat_map_host when used and handed on as they are to the callees that take the address.
 *
 * ROM: 0x800BD2C8 (1884 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"

void tex_dl_scroll_at(u32 commands, s32 x, s32 y, s32 right, s32 bottom);   /* render/tex_dl_scroll.c */
void tex_dl_set_image_at(u32 addr, u32 value);                                /* render/tex_dl_set_image.c */

/* The records of the animation tables: native structs, fields in host order. */
typedef struct PaletteAnimation {
    u32 owner;         /* the texture object the palette belongs to; 0 ends the list */
    s16 first;
    s16 last;
    s8 step;
    u8 action;
    s16 ticks;
    f32 delay;
    u32 data;          /* the palette (u16 entries), or the texture's display list for actions 9 and 10 */
} PaletteAnimation;

typedef struct ObjectAnimation {
    s16 count;         /* frames; 0 ends the list */
    s16 object_index;  /* the frame whose object is changed */
    s16 direction;
    s16 index;
    f32 delay;
    f32 interval;
    u32 frames;
} ObjectAnimation;

typedef struct AnimationFrame {
    u32 unk_0;
    u32 object;
    u32 commands;
} AnimationFrame;

typedef struct ObjectView {
    u32 raw_0[6];
    u32 commands;
    u32 flags;
    u32 raw_20[2];
} ObjectView;

#define STATIC_FRAMES static_flipbook_frames   /* the static frame table the first six tracks use (the animation records hold its address) */

void tex_anim_update(void);

/* Rotates, swaps and recolours the palette entries of the track's palette animations whose delay has run out, then steps the object animations
 * (frame index, and the object's commands or image). */
void tex_anim_update(void)
{
    PaletteAnimation *pa;
    ObjectAnimation *oa;
    u16 saved;
    s32 i;
    s32 offset;

    if ((gstate & 8) && !expansion_pak)
        return;
    pa = (PaletteAnimation *)nat_map_host(NAT_AT(tex_anim_table, track_index).row);
    if (pa != NULL && pa->owner != 0) {
        do {
            pa->delay = pa->delay - tick_dt;
            if (!(pa->delay > 0.0f)) {
                u16 *palette = (u16 *)nat_map_host(pa->data);

                pa->delay = pa->delay + (f32)pa->ticks * 0.0333333f;
                switch ((s32)pa->action) {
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
                    pa->action = 5;
                    pa->delay = 10.0f;
                    break;
                case 5:
                    palette[pa->first + 2] = 321;
                    palette[pa->first + 1] = 65473;
                    palette[pa->first] = 10241;
                    pa->action = 4;
                    pa->delay = 0.5f;
                    break;
                case 4:
                    palette[pa->first + 2] = 321;
                    palette[pa->first + 1] = 10561;
                    palette[pa->first] = 63489;
                    pa->action = 6;
                    pa->delay = 10.5f;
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
            pa++;
        } while (pa->owner != 0);
    }
    oa = (ObjectAnimation *)nat_map_host(NAT_AT(tex_flipbook_table, track_index).sequence);
    if (oa != NULL && oa->count != 0) {
        do {
            if (!(!expansion_pak && track_index >= 0 && track_index < 6 && oa->frames == nat_map_n64(&STATIC_FRAMES[0]))) {
                oa->delay = oa->delay - tick_dt;
                if (oa->delay <= 0.0f) {
                    AnimationFrame *frames;
                    ObjectView *object;

                    oa->delay = oa->interval;
                    if (oa->direction) {
                        oa->index = (s16)(oa->index + 1);
                        if (oa->index >= oa->count)
                            oa->index = 0;
                    } else {
                        oa->index = (s16)(oa->index - 1);
                        if (oa->index < 0)
                            oa->index = (s16)(oa->count - 1);
                    }
                    frames = (AnimationFrame *)nat_map_host(oa->frames);
                    object = (ObjectView *)nat_map_host(frames[nat_index(oa->object_index, 1024, __LINE__)].object);
                    /* the frame index is kept below the frame count by the wrap above; a stored index outside the table is a fault, not a read past it */
                    if (object->flags & 134217728)
                        object->commands = frames[nat_index(oa->index, oa->count, __LINE__)].commands;
                    else
                        tex_dl_set_image_at(object->commands, frames[nat_index(oa->index, oa->count, __LINE__)].commands);
                }
            }
            oa++;
        } while (oa->count != 0);
    }
}
