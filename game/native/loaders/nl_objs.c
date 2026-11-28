/*
 * nl_objs.c -- OBJS containers: parse into native structs, serialize back (nl_objs.h).
 *
 * Original: res_slot_fixup 0x80096CA8 with res_chunks_init 0x80096C28, lookup_with_output 0x80096B5C,
 * dl_relocate, dl_image_addrs_rebase, res_models_mirror_apply.
 *
 * What the original does to the RAM copy, and what happens here:
 *  - header +0 (entry table offset) and every entry's offset become absolute: here they are pointers
 *    (chunk.data), converted back by the address map when serialized;
 *  - TXHD image and PLHD colour words get the IMAG address added: here pointers into the IMAG chunk;
 *  - OBHD level display-list and vertex words get the block address added: here pointers into the file's
 *    blob; the display lists themselves are relocated (nl_dl_relocate) because the GPU side reads their
 *    address words;
 *  - TXLD image addresses are rebased (nl_dl_image_addrs_rebase);
 *  - PTHD link and key words (level geometry, ids 101..119) get the block address added: here pointers.
 */
#include "nl_internal.h"
#include <stdlib.h>
#include <stdio.h>

#define TAG(a, b, c, d) ((u32)(a) << 24 | (u32)(b) << 16 | (u32)(c) << 8 | (u32)(d))
#define MODEL_SIZE 0x58u
#define TEX_SIZE 0x24u
#define PAL_SIZE 0x18u
#define PTHD_SIZE 0x24u
#define KEY_SIZE 0x44u
#define ENT_SIZE 12u

void *nl_alloc(size_t n)
{
    void *p = calloc(1, n ? n : 1);
    if (!p)
        abort();
    return p;
}

u32 nl_n64_of(const NlRes *r, const void *p)
{
    if (!p)
        return 0;
    if ((const u8 *)p == r->blob + r->size)
        return r->p.base + (u32)r->size;
    return nl_map_n64(&r->map, p);
}

const NlObjs *nl_res_objs(const NlRes *r)
{
    return r && r->ops == &nl_ops_objs ? (const NlObjs *)r->data : NULL;
}

/* ---- typed regions ------------------------------------------------------------------------------- */
enum { R_OBHD, R_PLHD, R_TXHD, R_PTHD, R_PATH, R_COUNT };

typedef struct Region {
    u32 off, size;       /* file range of the chunk */
    u32 stride;          /* file record size */
    u32 nstride;         /* native record size */
    u32 count;
    void *arr;           /* native array (NULL when count is 0) */
} Region;

typedef struct Ctx {
    NlRes *r;
    NlObjs *o;
    const u8 *file;
    u32 imag_off;
    int level_geom;      /* ids 101..119: PTHD pointers are relocated */
    Region reg[R_COUNT];
} Ctx;

/* the native pointer for a container offset: into a typed array on a record boundary, else the blob */
static u8 *ptr_of_off(Ctx *c, u32 off)
{
    for (int i = 0; i < R_COUNT; i++) {
        Region *g = &c->reg[i];
        if (g->arr && off >= g->off && off < g->off + g->size) {
            u32 d = off - g->off;
            if (d % g->stride) {
                c->r->bad_ptrs++;
                return NULL;
            }
            return (u8 *)g->arr + (size_t)(d / g->stride) * g->nstride;
        }
    }
    if (off > c->r->size) {
        c->r->bad_ptrs++;
        return NULL;
    }
    return c->r->blob + off;
}

static void copy_name(char *dst, const u8 *src, size_t n)
{
    memcpy(dst, src, n);
}

static int tag_is(const NlChunk *c, const char *t)
{
    return memcmp(c->tag, t, 4) == 0;
}

/* ---- load ---------------------------------------------------------------------------------------- */
static int objs_load(NlRes *r, const u8 *file, size_t size, const char **err)
{
    NlObjs *o = (NlObjs *)nl_alloc(sizeof *o);
    Ctx c;
    u32 eo, cnt;

    r->data = o;
    memset(&c, 0, sizeof c);
    c.r = r;
    c.o = o;
    c.file = file;
    c.level_geom = r->id >= 101 && r->id <= 119;
    if (size < 8) {
        *err = "objs: file shorter than its header";
        return -1;
    }
    eo = nl_be32(file);
    cnt = nl_be32(file + 4);
    if (eo & (1u << 31) || eo + (u64)cnt * ENT_SIZE > size || cnt > 64) {
        *err = "objs: chunk table outside the file";
        return -1;
    }
    r->blob = (u8 *)nl_alloc(size + 16);
    memcpy(r->blob, file, size);
    r->size = size;

    /* the chunk table */
    o->nchunks = (int)cnt;
    o->chunks = (NlChunk *)nl_alloc(sizeof(NlChunk) * (cnt ? cnt : 1));
    u32 off_of[64];
    for (u32 i = 0; i < cnt; i++) {
        const u8 *e = file + eo + i * ENT_SIZE;
        memcpy(o->chunks[i].tag, e, 4);
        off_of[i] = nl_be32(e + 4);
        o->chunks[i].aux = nl_be32(e + 8);
        if (off_of[i] > size) {
            *err = "objs: chunk offset outside the file";
            return -1;
        }
    }

    /* locate the typed chunks and the blob chunks */
    static const struct { const char *tag; int reg; u32 stride, nstride; } T[] = {
        { "OBHD", R_OBHD, MODEL_SIZE, sizeof(NlModel) },
        { "PLHD", R_PLHD, PAL_SIZE, sizeof(NlPalette) },
        { "TXHD", R_TXHD, TEX_SIZE, sizeof(NlTexture) },
        { "PTHD", R_PTHD, PTHD_SIZE, sizeof(NlPathHead) },
    };
    for (u32 i = 0; i < cnt; i++) {
        NlChunk *ch = &o->chunks[i];
        for (size_t t = 0; t < sizeof T / sizeof T[0]; t++) {
            if (!tag_is(ch, T[t].tag))
                continue;
            Region *g = &c.reg[T[t].reg];
            g->off = off_of[i];
            g->stride = T[t].stride;
            g->nstride = T[t].nstride;
            g->count = ch->aux;
            g->size = ch->aux * T[t].stride;
            if ((u64)g->off + g->size > size) {
                *err = "objs: typed chunk outside the file";
                return -1;
            }
            if (g->count) {
                g->arr = nl_alloc((size_t)g->count * g->nstride);
            }
        }
        if (tag_is(ch, "PATH")) {
            Region *g = &c.reg[R_PATH];
            g->off = off_of[i];
            g->stride = KEY_SIZE;
            g->nstride = sizeof(NlPathKey);
            g->count = ch->aux / KEY_SIZE;
            g->size = g->count * KEY_SIZE;
            if (ch->aux % KEY_SIZE || (u64)g->off + g->size > size) {
                *err = "objs: PATH chunk is not a whole number of keys";
                return -1;
            }
            if (g->count)
                g->arr = nl_alloc((size_t)g->count * g->nstride);
        }
        if (tag_is(ch, "IMAG")) {
            o->imag_size = ch->aux;
            c.imag_off = off_of[i];
        }
        if (tag_is(ch, "TXLD"))
            o->txld_size = ch->aux;
        if (tag_is(ch, "OBJS"))
            o->objs_size = ch->aux;
    }

    /* the typed arrays are read from the pristine file; their bytes leave the blob */
    nl_map_add(&r->map, r->p.base, (u32)size, r->blob, "blob");
    r->typed += 8 + (size_t)cnt * ENT_SIZE;
    memset(r->blob, 0, 8);
    memset(r->blob + eo, 0, (size_t)cnt * ENT_SIZE);
    for (int i = 0; i < R_COUNT; i++) {
        Region *g = &c.reg[i];
        if (!g->arr)
            continue;
        memset(r->blob + g->off, 0, g->size);
        r->typed += g->size;
        nl_map_add_array(&r->map, r->p.base + g->off, g->stride, g->arr, g->nstride, g->count,
                         i == R_OBHD ? "OBHD" : i == R_PLHD ? "PLHD" : i == R_TXHD ? "TXHD" : i == R_PTHD ? "PTHD" : "PATH");
    }
    o->nmodels = (int)c.reg[R_OBHD].count;
    o->models = (NlModel *)c.reg[R_OBHD].arr;
    o->npalettes = (int)c.reg[R_PLHD].count;
    o->palettes = (NlPalette *)c.reg[R_PLHD].arr;
    o->ntextures = (int)c.reg[R_TXHD].count;
    o->textures = (NlTexture *)c.reg[R_TXHD].arr;
    o->npaths = (int)c.reg[R_PTHD].count;
    o->paths = (NlPathHead *)c.reg[R_PTHD].arr;
    o->nkeys = (int)c.reg[R_PATH].count;
    o->keys = (NlPathKey *)c.reg[R_PATH].arr;

    /* chunk table entries: pointers */
    nl_map_add_array(&r->map, r->p.base + eo, ENT_SIZE, o->chunks, sizeof(NlChunk), cnt, "chunk table");
    for (u32 i = 0; i < cnt; i++) {
        o->chunks[i].data = ptr_of_off(&c, off_of[i]);
        r->nptr++;
        if (tag_is(&o->chunks[i], "IMAG"))
            o->imag = o->chunks[i].data;
        if (tag_is(&o->chunks[i], "TXLD"))
            o->txld = o->chunks[i].data;
        if (tag_is(&o->chunks[i], "OBJS"))
            o->objs = o->chunks[i].data;
    }

    /* OBHD */
    for (int i = 0; i < o->nmodels; i++) {
        const u8 *s = file + c.reg[R_OBHD].off + (size_t)i * MODEL_SIZE;
        NlModel *m = &o->models[i];
        copy_name(m->name, s, 12);
        m->fmt = nl_be32(s + 0x0C);
        m->radius = nl_bef32(s + 0x10);
        m->spare = nl_be16(s + 0x14);
        m->nlevels = (s16)nl_be16(s + 0x16);
        for (int k = 0; k < 4; k++) {
            NlModelLevel *lv = &m->level[k];
            const u8 *ls = s + 0x1C + 16 * k;
            lv->dist = nl_bef32(ls);
            u32 dl = nl_be32(ls + 4), vt = nl_be32(ls + 8);
            lv->tex = nl_be16(s + 0x18 + 16 * k);
            lv->flags = nl_be16(s + 0x1A + 16 * k);
            if (k < m->nlevels) {
                lv->dl = ptr_of_off(&c, dl);
                lv->vtx = ptr_of_off(&c, vt);
                r->nptr += 2;
            } else {
                lv->raw_dl = dl;
                lv->raw_vtx = vt;
            }
        }
    }
    /* TXHD */
    for (int i = 0; i < o->ntextures; i++) {
        const u8 *s = file + c.reg[R_TXHD].off + (size_t)i * TEX_SIZE;
        NlTexture *t = &o->textures[i];
        copy_name(t->name, s, 16);
        t->width = nl_be16(s + 0x10);
        t->height = nl_be16(s + 0x12);
        t->siz = s[0x14];
        t->fmt = s[0x15];
        t->palette = (s16)nl_be16(s + 0x16);
        t->image = ptr_of_off(&c, c.imag_off + nl_be32(s + 0x18));
        t->flags = nl_be32(s + 0x1C);
        t->spare = nl_be32(s + 0x20);
        r->nptr++;
    }
    /* PLHD */
    for (int i = 0; i < o->npalettes; i++) {
        const u8 *s = file + c.reg[R_PLHD].off + (size_t)i * PAL_SIZE;
        NlPalette *p = &o->palettes[i];
        copy_name(p->name, s, 16);
        p->first = s[0x10];
        p->last = s[0x11];
        p->spare = nl_be16(s + 0x12);
        p->colors = ptr_of_off(&c, c.imag_off + nl_be32(s + 0x14));
        r->nptr++;
    }
    /* PATH */
    for (int i = 0; i < o->nkeys; i++) {
        const u8 *s = file + c.reg[R_PATH].off + (size_t)i * KEY_SIZE;
        NlPathKey *k = &o->keys[i];
        for (int j = 0; j < 3; j++) {
            k->pos[j] = nl_bef32(s + 4 * j);
            k->dir[j] = nl_bef32(s + 0x0C + 4 * j);
            k->scale[j] = nl_bef32(s + 0x18 + 4 * j);
        }
        for (int j = 0; j < 4; j++)
            k->quat[j] = nl_bef32(s + 0x24 + 4 * j);
        k->seg_len = nl_bef32(s + 0x34);
        k->seg_time = nl_bef32(s + 0x38);
        k->speed = nl_bef32(s + 0x3C);
        k->flags = nl_be32(s + 0x40);
    }
    /* PTHD */
    if (o->npaths && !c.level_geom) {
        *err = "objs: PTHD in a resource outside the level geometry";
        return -1;
    }
    for (int i = 0; i < o->npaths; i++) {
        const u8 *s = file + c.reg[R_PTHD].off + (size_t)i * PTHD_SIZE;
        NlPathHead *p = &o->paths[i];
        copy_name(p->name, s, 16);
        p->flags = nl_be32(s + 0x10);
        p->nkeys = (s16)nl_be16(s + 0x14);
        p->sound = (s16)nl_be16(s + 0x16);
        p->link = ptr_of_off(&c, nl_be32(s + 0x18));
        p->keys = (NlPathKey *)ptr_of_off(&c, nl_be32(s + 0x1C));
        p->anim_record = nl_be32(s + 0x20);
        r->nptr += 2;
    }

    /* display-list passes of the loader (first load) */
    if (o->txld && o->txld_size)
        nl_dl_image_addrs_rebase(o->txld, o->txld + o->txld_size, r->p.base + c.imag_off);
    for (int i = 0; i < o->nmodels; i++) {
        NlModel *m = &o->models[i];
        for (int k = 0; k < m->nlevels && k < 4; k++) {
            if (!m->level[k].dl)
                continue;
            nl_dl_relocate(&r->map, m->level[k].dl, r->blob + r->size, r->p.base, -1, r->p.mirror != 0, r->p.flags, &r->dl);
        }
    }
    if (r->p.mirror)
        nl_objs_mirror_apply(r, 1);
    return 0;
}

int nl_objs_mirror_apply(NlRes *r, int mirror)
{
    NlObjs *o = (NlObjs *)r->data;
    NlDlStats st = { 0, 0 };
    if ((mirror != 0) == (o->mirrored != 0))
        return 0;
    for (int i = 0; i < o->nmodels; i++) {
        NlModel *m = &o->models[i];
        for (int k = 0; k < 4; k++) {
            u8 *dl = m->level[k].dl;
            if (!dl && m->level[k].raw_dl)
                dl = (u8 *)nl_map_host(&r->map, m->level[k].raw_dl);
            if (dl)
                nl_dl_flip_winding(&r->map, dl, &st);
        }
    }
    o->mirrored = mirror != 0;
    r->dl.unresolved += st.unresolved;
    r->dl.overrun += st.overrun;
    return st.unresolved + st.overrun;
}

const NlModel *nl_objs_find_model(const NlObjs *o, const char *name)
{
    size_t n = strlen(name);
    for (int i = 0; i < o->nmodels; i++)
        if (n <= 12 && strncmp(o->models[i].name, name, 12) == 0 && (n == 12 || o->models[i].name[n] == 0))
            return &o->models[i];
    return NULL;
}

/* ---- serialize ----------------------------------------------------------------------------------- */
u32 (*nl_outside_n64)(const void *p);

/* the word of a pointer a record of the resource holds: the address of the resource's object, else of the place outside it (nl_outside_n64) */
static u32 pointer_word(const NlRes *r, const void *p)
{
    u32 word = nl_n64_of(r, p);

    if (word == 0 && p != NULL && nl_outside_n64 != NULL)
        word = nl_outside_n64(p);
    return word;
}

static size_t objs_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    (void)final;
    const NlObjs *o = (const NlObjs *)r->data;
    u32 base = r->p.base;
    if (cap < r->size)
        return 0;
    memcpy(out, r->blob, r->size);

    /* find the chunk table's file offset: it is the registered array of NlChunk */
    u32 eo = nl_n64_of(r, o->chunks) - base;
    nl_put32(out + 0, base + eo);
    nl_put32(out + 4, (u32)o->nchunks);
    for (int i = 0; i < o->nchunks; i++) {
        const NlChunk *ch = &o->chunks[i];
        u8 *e = out + eo + (size_t)i * ENT_SIZE;
        memcpy(e, ch->tag, 4);
        nl_put32(e + 4, nl_n64_of(r, ch->data));
        nl_put32(e + 8, ch->aux);
    }
    for (int i = 0; i < o->nmodels; i++) {
        const NlModel *m = &o->models[i];
        u8 *s = out + (nl_n64_of(r, m) - base);
        memcpy(s, m->name, 12);
        nl_put32(s + 0x0C, m->fmt);
        nl_putf32(s + 0x10, m->radius);
        nl_put16(s + 0x14, m->spare);
        nl_put16(s + 0x16, (u16)m->nlevels);
        for (int k = 0; k < 4; k++) {
            const NlModelLevel *lv = &m->level[k];
            u8 *ls = s + 0x1C + 16 * k;
            nl_putf32(ls, lv->dist);
            nl_put32(ls + 4, lv->dl ? pointer_word(r, lv->dl) : lv->raw_dl);
            nl_put32(ls + 8, lv->vtx ? pointer_word(r, lv->vtx) : lv->raw_vtx);
            nl_put16(s + 0x18 + 16 * k, lv->tex);
            nl_put16(s + 0x1A + 16 * k, lv->flags);
        }
    }
    for (int i = 0; i < o->ntextures; i++) {
        const NlTexture *t = &o->textures[i];
        u8 *s = out + (nl_n64_of(r, t) - base);
        memcpy(s, t->name, 16);
        nl_put16(s + 0x10, t->width);
        nl_put16(s + 0x12, t->height);
        s[0x14] = t->siz;
        s[0x15] = t->fmt;
        nl_put16(s + 0x16, (u16)t->palette);
        nl_put32(s + 0x18, pointer_word(r, t->image));
        nl_put32(s + 0x1C, t->flags);
        nl_put32(s + 0x20, t->spare);
    }
    for (int i = 0; i < o->npalettes; i++) {
        const NlPalette *p = &o->palettes[i];
        u8 *s = out + (nl_n64_of(r, p) - base);
        memcpy(s, p->name, 16);
        s[0x10] = p->first;
        s[0x11] = p->last;
        nl_put16(s + 0x12, p->spare);
        nl_put32(s + 0x14, pointer_word(r, p->colors));
    }
    for (int i = 0; i < o->nkeys; i++) {
        const NlPathKey *k = &o->keys[i];
        u8 *s = out + (nl_n64_of(r, k) - base);
        for (int j = 0; j < 3; j++) {
            nl_putf32(s + 4 * j, k->pos[j]);
            nl_putf32(s + 0x0C + 4 * j, k->dir[j]);
            nl_putf32(s + 0x18 + 4 * j, k->scale[j]);
        }
        for (int j = 0; j < 4; j++)
            nl_putf32(s + 0x24 + 4 * j, k->quat[j]);
        nl_putf32(s + 0x34, k->seg_len);
        nl_putf32(s + 0x38, k->seg_time);
        nl_putf32(s + 0x3C, k->speed);
        nl_put32(s + 0x40, k->flags);
    }
    for (int i = 0; i < o->npaths; i++) {
        const NlPathHead *p = &o->paths[i];
        u8 *s = out + (nl_n64_of(r, p) - base);
        memcpy(s, p->name, 16);
        nl_put32(s + 0x10, p->flags);
        nl_put16(s + 0x14, (u16)p->nkeys);
        nl_put16(s + 0x16, (u16)p->sound);
        nl_put32(s + 0x18, nl_n64_of(r, p->link));
        nl_put32(s + 0x1C, nl_n64_of(r, p->keys));
        nl_put32(s + 0x20, p->anim_record);
    }
    return r->size;
}

static void objs_release(NlRes *r)
{
    NlObjs *o = (NlObjs *)r->data;
    if (!o)
        return;
    free(o->chunks);
    free(o->models);
    free(o->textures);
    free(o->palettes);
    free(o->paths);
    free(o->keys);
    free(o);
    r->data = NULL;
}

const NlFmtOps nl_ops_objs = { NL_FMT_OBJS, "OBJS", objs_load, objs_serialize, objs_release };
