/*
 * tex_anim_update — per-frame palette and texture animation update.
 *
 * Per-frame update of the track's texture animations. The track number is the
 * s8 track_index. It returns at once when gstate & 8 is set and
 * the track-animation override flag is zero.
 * First the palette animations (20-byte records of tex_anim_table[track], ended by a
 * null owner), each with a countdown that is refilled when it runs out. Actions:
 * 0 and 1 rotate the palette entries first..last up or down by one; 2 and 3 swap
 * or rotate blocks of entries; 4, 5 and 6 cycle three fixed palette entries
 * through three colour states with different delays; 7 and 8 light up a row of
 * entries step by step; 9 and 10 move the first/last field and scroll the
 * texture's display list in x or y with tex_dl_scroll.
 * Then the object animations (20-byte records of tex_flipbook_table[track], ended by a
 * zero count): when the delay has run out, the frame index steps up or down
 * (wrapping) and the object's image address is set from the frame table, with
 * tex_dl_set_image, or its commands pointer when flag 0x8000000 is set.
 * Records using the static frame table are skipped when that flag is zero
 * and the track number is 0 to 5.
 *
 * ROM: 0x800BD2C8 (1884 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "thunk_words.h"

void tex_dl_scroll_at(u32 commands, s32 x, s32 y, s32 right, s32 bottom);   /* render/tex_dl_scroll.c */
void tex_dl_set_image_at(u32 addr, u32 value);                                /* render/tex_dl_set_image.c */

/* The animation tables belong to the resource loaders in the end state (they own the arrays and register them with nat_foreign_add); these are
 * the records as native structs, fields in host order, N64 layout sizes in the comments. The u32 words are handles to other loader objects
 * (a palette, a display list, a frame table, a texture): they are resolved with nat_map_host when used and handed on as they are to the
 * callees that take the N64 address. */
typedef struct PaletteAnimation {   /* 20 bytes */
    u32 owner;         /* +0: the texture object the palette belongs to; 0 ends the list */
    s16 first;         /* +4 */
    s16 last;          /* +6 */
    s8 step;           /* +8 */
    u8 action;         /* +9 */
    s16 ticks;         /* +10 */
    f32 delay;         /* +12 */
    u32 data;          /* +16: the palette (u16 entries), or the texture's display list for actions 9 and 10 */
} PaletteAnimation;

typedef struct ObjectAnimation {    /* 20 bytes */
    s16 count;         /* +0: frames; 0 ends the list */
    s16 object_index;  /* +2: the frame whose object is changed */
    s16 direction;     /* +4 */
    s16 index;         /* +6 */
    f32 delay;         /* +8 */
    f32 interval;      /* +12 */
    u32 frames;        /* +16 */
} ObjectAnimation;

typedef struct AnimationFrame {     /* 12 bytes */
    u32 unk_0;
    u32 object;        /* +4 */
    u32 commands;      /* +8 */
} AnimationFrame;

typedef struct ObjectView {         /* 36 bytes */
    u32 raw_0[6];
    u32 commands;      /* +24 */
    u32 flags;         /* +28 */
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
                    pa->delay = 1.0e1f;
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

/* ---- the thunk: the records the call reaches, as the loader would register them */
static u32 be32at(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static u32 be16at(const u8 *p) { return (u32)((p[0] << 8) | p[1]); }
static void put32at(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static void put16at(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }

static void pa_fill(void *host, const u8 *be)
{
    PaletteAnimation *p = (PaletteAnimation *)host;
    u32 d = be32at(be + 12);

    p->owner = be32at(be);
    p->first = (s16)be16at(be + 4);
    p->last = (s16)be16at(be + 6);
    p->step = (s8)be[8];
    p->action = be[9];
    p->ticks = (s16)be16at(be + 10);
    memcpy(&p->delay, &d, 4);
    p->data = be32at(be + 16);
}

static void pa_spill(u8 *be, const void *host)
{
    const PaletteAnimation *p = (const PaletteAnimation *)host;
    u32 d;

    memcpy(&d, &p->delay, 4);
    put32at(be, p->owner);
    put16at(be + 4, (u16)p->first);
    put16at(be + 6, (u16)p->last);
    be[8] = (u8)p->step;
    be[9] = p->action;
    put16at(be + 10, (u16)p->ticks);
    put32at(be + 12, d);
    put32at(be + 16, p->data);
}

static void oa_fill(void *host, const u8 *be)
{
    ObjectAnimation *o = (ObjectAnimation *)host;
    u32 d = be32at(be + 8), iv = be32at(be + 12);

    o->count = (s16)be16at(be);
    o->object_index = (s16)be16at(be + 2);
    o->direction = (s16)be16at(be + 4);
    o->index = (s16)be16at(be + 6);
    memcpy(&o->delay, &d, 4);
    memcpy(&o->interval, &iv, 4);
    o->frames = be32at(be + 16);
}

static void oa_spill(u8 *be, const void *host)
{
    const ObjectAnimation *o = (const ObjectAnimation *)host;
    u32 d, iv;

    memcpy(&d, &o->delay, 4);
    memcpy(&iv, &o->interval, 4);
    put16at(be, (u16)o->count);
    put16at(be + 2, (u16)o->object_index);
    put16at(be + 4, (u16)o->direction);
    put16at(be + 6, (u16)o->index);
    put32at(be + 8, d);
    put32at(be + 12, iv);
    put32at(be + 16, o->frames);
}

static void frame_fill(void *host, const u8 *be)
{
    AnimationFrame *f = (AnimationFrame *)host;

    f->unk_0 = be32at(be);
    f->object = be32at(be + 4);
    f->commands = be32at(be + 8);
}

static void frame_spill(u8 *be, const void *host)
{
    const AnimationFrame *f = (const AnimationFrame *)host;

    put32at(be, f->unk_0);
    put32at(be + 4, f->object);
    put32at(be + 8, f->commands);
}

static void object_fill(void *host, const u8 *be)
{
    ObjectView *o = (ObjectView *)host;
    s32 k;

    for (k = 0; k < 6; k++)
        o->raw_0[k] = be32at(be + 4 * k);
    o->commands = be32at(be + 24);
    o->flags = be32at(be + 28);
    o->raw_20[0] = be32at(be + 32);
    o->raw_20[1] = 0;
}

static void object_spill(u8 *be, const void *host)
{
    const ObjectView *o = (const ObjectView *)host;
    s32 k;

    for (k = 0; k < 6; k++)
        put32at(be + 4 * k, o->raw_0[k]);
    put32at(be + 24, o->commands);
    put32at(be + 28, o->flags);
    put32at(be + 32, o->raw_20[0]);
}

static void palette_fill(void *host, const u8 *be)
{
    *(u16 *)host = (u16)be16at(be);
}

static void palette_spill(u8 *be, const void *host)
{
    put16at(be, *(const u16 *)host);
}

#define MAX_NEEDS 96
typedef struct Need { u32 addr; u32 entries; int kind; } Need;
typedef struct Needs { Need list[MAX_NEEDS]; u32 n; } Needs;

/* the largest number of entries wanted at an address (a table that two animations share is registered once) */
static void need_add(Needs *ns, u32 addr, u32 entries, int kind)
{
    u32 k;

    if (addr == 0)
        return;
    for (k = 0; k < ns->n; k++) {
        if (ns->list[k].addr == addr && ns->list[k].kind == kind) {
            if (entries > ns->list[k].entries)
                ns->list[k].entries = entries;
            return;
        }
    }
    if (ns->n < MAX_NEEDS) {
        ns->list[ns->n].addr = addr;
        ns->list[ns->n].entries = entries;
        ns->list[ns->n].kind = kind;
        ns->n++;
    }
}

enum { NEED_PA, NEED_OA, NEED_FRAMES, NEED_OBJECT, NEED_PALETTE };

PPRet pp_thunk_tex_anim_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    Needs needs;
    ThunkArray loaded[MAX_NEEDS];
    u32 k, n, m;

    needs.n = 0;
    if (!((gstate & 8) && !expansion_pak) && track_index >= 0 && track_index < 38) {
        u32 row = NAT_AT(tex_anim_table, track_index).row;
        u32 seq = NAT_AT(tex_flipbook_table, track_index).sequence;

        if (row != 0) {
            for (n = 0; n < 64 && nat_peek_u32(row + 20 * n) != 0; n++)
                ;
            need_add(&needs, row, n + 1, NEED_PA);
            for (k = 0; k < n; k++) {
                u32 action = (nat_peek_u32(row + 20 * k + 8) >> 16) & 0xFF;

                if (action <= 8)
                    need_add(&needs, nat_peek_u32(row + 20 * k + 16), 1024, NEED_PALETTE);
            }
        }
        if (seq != 0) {
            for (n = 0; n < 64 && (s16)(nat_peek_u32(seq + 20 * n) >> 16) != 0; n++)
                ;
            need_add(&needs, seq, n + 1, NEED_OA);
            for (k = 0; k < n; k++) {
                u32 count = (u32)(s16)(nat_peek_u32(seq + 20 * k) >> 16);
                u32 object_index = nat_peek_u32(seq + 20 * k) & 0xFFFF;
                u32 frames = nat_peek_u32(seq + 20 * k + 16);
                u32 entries = count > object_index + 1 ? count : object_index + 1;

                if (frames != 0 && entries <= 1024) {
                    need_add(&needs, frames, entries, NEED_FRAMES);
                    need_add(&needs, nat_peek_u32(frames + 12 * object_index + 4), 1, NEED_OBJECT);
                }
            }
        }
    }
    for (m = 0; m < needs.n; m++) {
        const Need *nd = &needs.list[m];

        switch (nd->kind) {
        case NEED_PA: thunk_array_load(&loaded[m], nd->addr, nd->entries, 20, sizeof(PaletteAnimation), pa_fill, pa_spill); break;
        case NEED_OA: thunk_array_load(&loaded[m], nd->addr, nd->entries, 20, sizeof(ObjectAnimation), oa_fill, oa_spill); break;
        case NEED_FRAMES: thunk_array_load(&loaded[m], nd->addr, nd->entries, 12, sizeof(AnimationFrame), frame_fill, frame_spill); break;
        case NEED_OBJECT: thunk_array_load(&loaded[m], nd->addr, 1, 36, sizeof(ObjectView), object_fill, object_spill); break;
        default: thunk_array_load(&loaded[m], nd->addr, nd->entries, 2, sizeof(u16), palette_fill, palette_spill); break;
        }
    }
    tex_anim_update();
    for (m = 0; m < needs.n; m++)
        thunk_array_store(&loaded[m]);
    return r;
}
const PPPortInfo pp_info_tex_anim_update = { "tex_anim_update", 0x800BD2C8u, "", 'v', 32, pp_thunk_tex_anim_update, 'g' };
