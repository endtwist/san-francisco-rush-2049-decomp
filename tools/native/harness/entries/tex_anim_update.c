/*
 * tex_anim_update -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The animation tables of the track (the palette animations, the object animations, their frame tables and object records, the palettes) belong to the
 * resource loaders, which keep them as arrays of native records in host order and register them with nat_foreign_add. A state imported from an image has
 * them as words. The entry does what the loader does for the records the call will reach (dc_thunk_array.h): it decodes them from the image words into
 * host arrays, registers them, and after the call writes back the words the call changed. The texture a sequence changes (the entry its item `maximum`
 * names) is a directory entry of a texture bank: it becomes the host NlTexture decoded from the words of the case, the record the loader makes, whose
 * image pointer and flags the function reads and writes.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "dc_thunk_array.h"
#include "dc_tex_banks.h"

typedef struct DcPaletteAnimation {
    u32 owner;
    s16 first;
    s16 last;
    s8 step;
    u8 action;
    s16 ticks;
    f32 delay;
    u32 data;
} DcPaletteAnimation;

typedef struct DcObjectAnimation {
    s16 count;
    s16 object_index;
    s16 direction;
    s16 index;
    f32 delay;
    f32 interval;
    u32 frames;
} DcObjectAnimation;

typedef struct DcAnimationFrame {
    u32 pad;
    u32 object;
    u32 commands;
} DcAnimationFrame;

void tex_anim_update(void);

static void dc_pa_fill(void *host, const u8 *be)
{
    DcPaletteAnimation *p = (DcPaletteAnimation *)host;
    u32 d = dc_be32(be + 12);

    p->owner = dc_be32(be);
    p->first = (s16)dc_be16(be + 4);
    p->last = (s16)dc_be16(be + 6);
    p->step = (s8)be[8];
    p->action = be[9];
    p->ticks = (s16)dc_be16(be + 10);
    memcpy(&p->delay, &d, 4);
    p->data = dc_be32(be + 16);
}

static void dc_pa_spill(u8 *be, const void *host)
{
    const DcPaletteAnimation *p = (const DcPaletteAnimation *)host;
    u32 d;

    memcpy(&d, &p->delay, 4);
    dc_put32(be, p->owner);
    dc_put16(be + 4, (u16)p->first);
    dc_put16(be + 6, (u16)p->last);
    be[8] = (u8)p->step;
    be[9] = p->action;
    dc_put16(be + 10, (u16)p->ticks);
    dc_put32(be + 12, d);
    dc_put32(be + 16, p->data);
}

static void dc_oa_fill(void *host, const u8 *be)
{
    DcObjectAnimation *o = (DcObjectAnimation *)host;
    u32 d = dc_be32(be + 8), iv = dc_be32(be + 12);

    o->count = (s16)dc_be16(be);
    o->object_index = (s16)dc_be16(be + 2);
    o->direction = (s16)dc_be16(be + 4);
    o->index = (s16)dc_be16(be + 6);
    memcpy(&o->delay, &d, 4);
    memcpy(&o->interval, &iv, 4);
    o->frames = dc_be32(be + 16);
}

static void dc_oa_spill(u8 *be, const void *host)
{
    const DcObjectAnimation *o = (const DcObjectAnimation *)host;
    u32 d, iv;

    memcpy(&d, &o->delay, 4);
    memcpy(&iv, &o->interval, 4);
    dc_put16(be, (u16)o->count);
    dc_put16(be + 2, (u16)o->object_index);
    dc_put16(be + 4, (u16)o->direction);
    dc_put16(be + 6, (u16)o->index);
    dc_put32(be + 8, d);
    dc_put32(be + 12, iv);
    dc_put32(be + 16, o->frames);
}

static void dc_frame_fill(void *host, const u8 *be)
{
    DcAnimationFrame *f = (DcAnimationFrame *)host;

    f->pad = dc_be32(be);
    f->object = dc_be32(be + 4);
    f->commands = dc_be32(be + 8);
}

static void dc_frame_spill(u8 *be, const void *host)
{
    const DcAnimationFrame *f = (const DcAnimationFrame *)host;

    dc_put32(be, f->pad);
    dc_put32(be + 4, f->object);
    dc_put32(be + 8, f->commands);
}

/* the texture entry (a directory entry of a texture bank, 0x24 bytes): the loader's NlTexture record; after the call the image and flags words are the
 * record's. The image pointer of a flipbook texture (flags bit 27) is the host pointer of its image word (dc_image_ptr); that of a display-list texture
 * names the list, whose image command the function changes by its address (tex_dl_set_image_at): a raw-run address is a one-byte view, which maps the
 * pointer back to the address and holds none of the command words the function writes */
static u8 *dc_list_ptr(u32 n64)
{
    u8 *p = (u8 *)nat_map_host(n64);

    if (nat_is_token(p) || dc_in_raw(p))
        return (u8 *)nat_bytes_view(n64, 1);
    return p;
}

static void dc_texture_fill(void *host, const u8 *be)
{
    NlTexture *t = (NlTexture *)host;
    u32 w = dc_be32(be + 0x18);
    s32 k;

    for (k = 0; k < 16; k++)
        t->name[k] = (char)be[k];
    t->width = (u16)dc_be16(be + 0x10);
    t->height = (u16)dc_be16(be + 0x12);
    t->siz = be[0x14];
    t->fmt = be[0x15];
    t->palette = (s16)dc_be16(be + 0x16);
    t->flags = dc_be32(be + 0x1C);
    t->image = w == 0 ? NULL : (t->flags & 134217728u) ? dc_image_ptr(w) : dc_list_ptr(w);
    t->spare = dc_be32(be + 0x20);
}

static void dc_texture_spill(u8 *be, const void *host)
{
    const NlTexture *t = (const NlTexture *)host;

    dc_put32(be + 0x18, t->image != NULL ? nat_map_n64(t->image) : 0u);
    dc_put32(be + 0x1C, t->flags);
}

static void dc_palette_fill(void *host, const u8 *be)
{
    *(u16 *)host = (u16)dc_be16(be);
}

static void dc_palette_spill(u8 *be, const void *host)
{
    dc_put16(be, *(const u16 *)host);
}

#define DC_MAX_NEEDS 96
typedef struct DcNeed { u32 addr; u32 entries; int kind; } DcNeed;
typedef struct DcNeeds { DcNeed list[DC_MAX_NEEDS]; u32 n; } DcNeeds;
enum { DC_NEED_PA, DC_NEED_OA, DC_NEED_FRAMES, DC_NEED_OBJECT, DC_NEED_PALETTE };

/* the largest number of entries wanted at an address (a table that two animations share is registered once) */
static void dc_need_add(DcNeeds *ns, u32 addr, u32 entries, int kind)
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
    if (ns->n < DC_MAX_NEEDS) {
        ns->list[ns->n].addr = addr;
        ns->list[ns->n].entries = entries;
        ns->list[ns->n].kind = kind;
        ns->n++;
    }
}

static PPRet dc_thunk_tex_anim_update(const PPArg *a)
{
    PPRet r;
    DcNeeds needs;
    DcArray loaded[DC_MAX_NEEDS];
    u32 k, n, m;

    memset(&r, 0, sizeof r);
    needs.n = 0;
    if (!((gstate & 8) && !expansion_pak) && track_index >= 0 && track_index < 38) {
        u32 row = NAT_AT(tex_anim_table, track_index).row != NULL ? nat_map_n64(NAT_AT(tex_anim_table, track_index).row) : 0;
        u32 seq = NAT_AT(tex_flipbook_table, track_index).sequence != NULL ? nat_map_n64(NAT_AT(tex_flipbook_table, track_index).sequence) : 0;

        if (row != 0) {
            for (n = 0; n < 64 && nat_peek_u32(row + 20 * n) != 0; n++)
                ;
            dc_need_add(&needs, row, n + 1, DC_NEED_PA);
            for (k = 0; k < n; k++) {
                u32 action = (nat_peek_u32(row + 20 * k + 8) >> 16) & 0xFF;

                if (action <= 8)
                    dc_need_add(&needs, nat_peek_u32(row + 20 * k + 16), 1024, DC_NEED_PALETTE);
            }
        }
        if (seq != 0) {
            for (n = 0; n < 64 && (s16)(nat_peek_u32(seq + 20 * n) >> 16) != 0; n++)
                ;
            dc_need_add(&needs, seq, n + 1, DC_NEED_OA);
            for (k = 0; k < n; k++) {
                u32 count = (u32)(s16)(nat_peek_u32(seq + 20 * k) >> 16);
                u32 object_index = nat_peek_u32(seq + 20 * k) & 0xFFFF;
                u32 frames = nat_peek_u32(seq + 20 * k + 16);
                u32 entries = count > object_index + 1 ? count : object_index + 1;

                if (frames != 0 && entries <= 1024) {
                    dc_need_add(&needs, frames, entries, DC_NEED_FRAMES);
                    dc_need_add(&needs, nat_peek_u32(frames + 12 * object_index + 4), 1, DC_NEED_OBJECT);
                }
            }
        }
    }
    for (m = 0; m < needs.n; m++) {
        const DcNeed *nd = &needs.list[m];

        switch (nd->kind) {
        case DC_NEED_PA: dc_array_load(&loaded[m], nd->addr, nd->entries, 20, sizeof(DcPaletteAnimation), dc_pa_fill, dc_pa_spill); break;
        case DC_NEED_OA: dc_array_load(&loaded[m], nd->addr, nd->entries, 20, sizeof(DcObjectAnimation), dc_oa_fill, dc_oa_spill); break;
        case DC_NEED_FRAMES: dc_array_load(&loaded[m], nd->addr, nd->entries, 12, sizeof(DcAnimationFrame), dc_frame_fill, dc_frame_spill); break;
        case DC_NEED_OBJECT: dc_array_load(&loaded[m], nd->addr, 1, DC_TEXTURE_ENTRY_N64, sizeof(NlTexture), dc_texture_fill, dc_texture_spill); break;
        default: dc_array_load(&loaded[m], nd->addr, nd->entries, 2, sizeof(u16), dc_palette_fill, dc_palette_spill); break;
        }
    }
    tex_anim_update();
    for (m = 0; m < needs.n; m++)
        dc_array_store(&loaded[m]);
    return r;
}
const PPPortInfo dc_info_tex_anim_update = { "tex_anim_update", 0x800BD2C8u, "", 'v', 32, dc_thunk_tex_anim_update, 'g' };
