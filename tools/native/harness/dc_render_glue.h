/*
 * dc_render_glue.h -- diffcheck harness glue for the entries of the render chain (render_display_list, scene_node_model_draw, scene_walk, render_view,
 * ui_frame_draw): the records native code reads through typed pointers are loader objects (NlTexture, NlPalette, NlModel) or plain records (DlRect)
 * at N64 addresses; a state imported from an image has them as words. A thunk makes the records the call will read from the image words, hands
 * the function pointers to them, and puts the pointers back to the address words before the state is exported. When the game itself holds real
 * pointers (after the switch) this header and the thunks are gone.
 */
#ifndef DC_RENDER_GLUE_H
#define DC_RENDER_GLUE_H
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "dc_vtx_origin.h"
#include "nat_view.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_gfx3d.h"

/* the two frame blocks of the image (game_late_init stores these in taskrec[i].commands; a call that never reads the task records has them as zero words) */
static const u32 nat_frame_base[2] = { 0x800586D0u, 0x8006A090u };

/* a texture record (TXHD, 36 bytes) from the words of the image at `a` */
static inline void nat_glue_tex(NlTexture *t, u32 a)
{
    u32 w;

    memset(t, 0, sizeof *t);
    w = nat_word_get(a + 0x10);
    t->width = (u16)(w >> 16);
    t->height = (u16)w;
    w = nat_word_get(a + 0x14);
    t->siz = (u8)(w >> 24);
    t->fmt = (u8)(w >> 16);
    t->palette = (s16)w;
    t->image = (u8 *)nat_map_host(nat_word_get(a + 0x18));
    t->flags = nat_word_get(a + 0x1C);
    t->spare = nat_word_get(a + 0x20);
}

/* a palette record (PLHD, 24 bytes) */
static inline void nat_glue_palette(NlPalette *p, u32 a)
{
    u32 w = nat_word_get(a + 0x10);

    memset(p, 0, sizeof *p);
    p->first = (u8)(w >> 24);
    p->last = (u8)(w >> 16);
    p->spare = (u16)w;
    p->colors = (u8 *)nat_map_host(nat_word_get(a + 0x14));
}

/* a rectangle (four halfwords) */
static inline void nat_glue_rect(DlRect *r, u32 a)
{
    u32 w0 = nat_word_get(a);
    u32 w1 = nat_word_get(a + 4);

    r->x0 = (u16)(w0 >> 16);
    r->y0 = (u16)w0;
    r->x1 = (u16)(w1 >> 16);
    r->y1 = (u16)w1;
}

/* the commands a call appends and the one before the cursor it may overwrite: a scratch copy of the list around the cursor word */
#define NAT_GLUE_CMDS 64
typedef struct NatGlueList {
    GfxCmd cmd[NAT_GLUE_CMDS + 1];      /* cmd[0] is the command before the cursor */
    u32 at;                             /* N64 address of cmd[1] */
    u32 cursor_word;                    /* the word that holds the cursor */
    GfxCmd *cursor;                     /* &cmd[1] before the call, the cursor the function leaves after it */
} NatGlueList;

static inline void nat_glue_list_open(NatGlueList *l, u32 cursor_word)
{
    u32 i;

    l->cursor_word = cursor_word;
    l->at = nat_word_get(cursor_word);
    for (i = 0; i < NAT_GLUE_CMDS + 1; i++) {
        l->cmd[i].w0 = nat_word_get(l->at - 8 + 8 * i);
        l->cmd[i].w1 = nat_word_get(l->at - 8 + 8 * i + 4);
    }
    l->cursor = &l->cmd[1];
}

/* writes back the commands from the one before the cursor to the cursor, and the cursor word when it moved */
static inline void nat_glue_list_close(NatGlueList *l)
{
    s32 n = (s32)(l->cursor - &l->cmd[1]);
    s32 i;

    if (n >= NAT_GLUE_CMDS)
        pp_fault("render chain: more commands than the thunk's scratch list", l->at);
    for (i = -1; i < n; i++) {
        if (nat_word_get(l->at + 8 * (u32)i) != l->cmd[1 + i].w0)
            nat_word_put(l->at + 8 * (u32)i, l->cmd[1 + i].w0);
        if (nat_word_get(l->at + 8 * (u32)i + 4) != l->cmd[1 + i].w1)
            nat_word_put(l->at + 8 * (u32)i + 4, l->cmd[1 + i].w1);
    }
    if (n != 0)
        nat_word_put(l->cursor_word, l->at + 8 * (u32)n);
}

/* ---- the frame block: the words of the image as the typed FrameDl the native code writes ---- */

static inline void nat_glue_head_set(FrameHead *h, u32 off, u32 w)
{
    u8 *p = (u8 *)h + off;

    if (off < 128 && (off < 64 || (off & 15) < 12)) {       /* halfword pairs: the viewports, the vertices' coordinates, flags and texture coordinates */
        u16 hi = (u16)(w >> 16);
        u16 lo = (u16)w;

        memcpy(p, &hi, 2);
        memcpy(p + 2, &lo, 2);
    } else if (off < 128 || (off >= 640 && off < 1664)) {     /* bytes: the vertices' colour, the look-at lights */
        p[0] = (u8)(w >> 24);
        p[1] = (u8)(w >> 16);
        p[2] = (u8)(w >> 8);
        p[3] = (u8)w;
    } else {                                                  /* words: the matrices */
        memcpy(p, &w, 4);
    }
}

static inline u32 nat_glue_head_get(const FrameHead *h, u32 off)
{
    const u8 *p = (const u8 *)h + off;
    u32 w;

    if (off < 128 && (off < 64 || (off & 15) < 12)) {
        u16 hi;
        u16 lo;

        memcpy(&hi, p, 2);
        memcpy(&lo, p + 2, 2);
        return (u32)hi << 16 | lo;
    }
    if (off < 128 || (off >= 640 && off < 1664))
        return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
    memcpy(&w, p, 4);
    return w;
}

/* ---- the vertex buffer of a frame: the words of the image as the typed VtxRec array the poly list writes ---- */

static inline void nat_glue_vtx_set(VtxRec *v, u32 k, u32 w)
{
    switch (k) {
    case 0: v->ob[0] = (s16)(w >> 16); v->ob[1] = (s16)w; break;
    case 1: v->ob[2] = (s16)(w >> 16); v->flag = (u16)w; break;
    case 2: v->tc[0] = (s16)(w >> 16); v->tc[1] = (s16)w; break;
    default: v->color[0] = (u8)(w >> 24); v->color[1] = (u8)(w >> 16); v->color[2] = (u8)(w >> 8); v->color[3] = (u8)w; break;
    }
}

static inline u32 nat_glue_vtx_get(const VtxRec *v, u32 k)
{
    switch (k) {
    case 0: return (u32)(u16)v->ob[0] << 16 | (u16)v->ob[1];
    case 1: return (u32)(u16)v->ob[2] << 16 | v->flag;
    case 2: return (u32)(u16)v->tc[0] << 16 | (u16)v->tc[1];
    default: return (u32)v->color[0] << 24 | (u32)v->color[1] << 16 | (u32)v->color[2] << 8 | v->color[3];
    }
}

/* ---- the scene: the frame block, the model lists and the node records the scene walk reaches ---- */

#define NAT_SCENE_ALLOCS 4096
#define NAT_SCENE_FIXES 8192

typedef struct NatScene {
    s32 frame;                          /* index of the frame block in use, -1: none */
    u32 frame_base;                     /* its N64 address */
    u32 *snapshot;                      /* the block's words as the image had them */
    u32 *vsnapshot;                     /* the frame's vertex buffer words as the image had them */
    u32 vtx_base;                       /* its N64 address */
    void *alloc[NAT_SCENE_ALLOCS];      /* host objects made for the call */
    s32 nalloc;
    struct { void **slot; u32 n64; int pinned; } fix[NAT_SCENE_FIXES];   /* pinned: the word goes back to n64 whatever the call left in it */   /* pointer words of the state that went from an address token to an object */
    s32 nfix;
    struct { s32 *slot; s32 old; } count[256];   /* record counts of the lists the image has no count for, raised for the call and put back at close */
    s32 ncount;
} NatScene;

/* the count word of a list the original never read is 0 in the image: the call sees as many records as it can reach and the word is put back */
static inline void nat_scene_count(NatScene *s, s32 *slot, s32 need)
{
    if (*slot >= need || s->ncount >= 256)
        return;
    s->count[s->ncount].slot = slot;
    s->count[s->ncount].old = *slot;
    s->ncount++;
    *slot = need;
}

static inline void nat_scene_fix(NatScene *s, void **slot, u32 n64)
{
    if (s->nfix >= NAT_SCENE_FIXES)
        pp_fault("render chain: too many pointer words to restore", n64);
    s->fix[s->nfix].slot = slot;
    s->fix[s->nfix].n64 = n64;
    s->fix[s->nfix].pinned = 0;
    s->nfix++;
}

/* a host object for the record at the address a pointer word names, registered for the address map; the pointer word is put back at close */
static inline void *nat_scene_obj(NatScene *s, void **slot, u32 n64_size, u32 host_size, void (*fill)(void *, u32))
{
    u32 a = nat_map_n64(*slot);
    void *h;

    if (a == 0)
        return NULL;
    h = nat_foreign_host(a);            /* a record of the scene made before (the address may also be covered by a block of the model, which holds other members) */
    if (h != NULL) {
        nat_scene_fix(s, slot, a);
        return h;
    }
    h = calloc(1, host_size);
    fill(h, a);
    nat_foreign_add(a, n64_size, h, host_size, 0, 0, "scene");
    s->alloc[s->nalloc++] = h;
    nat_scene_fix(s, slot, a);
    return h;
}

/* a host object for the record at address `a` of a word that is not a pointer in the model (the image and palette words of a sprite slot) */
static inline void *nat_scene_at(NatScene *s, u32 a, u32 n64_size, u32 host_size, void (*fill)(void *, u32))
{
    void *h;

    if (a == 0)
        return NULL;
    h = nat_foreign_host(a);
    if (h != NULL)
        return h;
    h = calloc(1, host_size);
    fill(h, a);
    nat_foreign_add(a, n64_size, h, host_size, 0, 0, "scene");
    s->alloc[s->nalloc++] = h;
    return h;
}

static void nat_fill_tex(void *h, u32 a) { nat_glue_tex((NlTexture *)h, a); }
static void nat_fill_palette(void *h, u32 a) { nat_glue_palette((NlPalette *)h, a); }
static void nat_fill_rect(void *h, u32 a) { nat_glue_rect((DlRect *)h, a); }
static void nat_fill_xform(void *h, u32 a)
{
    u32 w[12];
    u32 i;

    for (i = 0; i < 12; i++)
        w[i] = nat_word_get(a + 4 * i);
    memcpy(h, w, sizeof w);
}

/* a viewport record (Vp16: four halfwords of scale, four of translation) and a scissor rectangle (Rect16) */
static void nat_fill_vp16(void *h, u32 a)
{
    s16 *v = (s16 *)h;
    u32 i;

    for (i = 0; i < 4; i++) {
        u32 w = nat_word_get(a + 4 * i);

        v[2 * i] = (s16)(w >> 16);
        v[2 * i + 1] = (s16)w;
    }
}
static void nat_fill_rect16(void *h, u32 a)
{
    s16 *v = (s16 *)h;
    u32 i;

    for (i = 0; i < 2; i++) {
        u32 w = nat_word_get(a + 4 * i);

        v[2 * i] = (s16)(w >> 16);
        v[2 * i + 1] = (s16)w;
    }
}
/* eight bytes as the game reads them (a colour the slot's palette word names) */
static void nat_fill_bytes8(void *h, u32 a)
{
    u8 *b = (u8 *)h;
    u32 i;

    for (i = 0; i < 8; i++)
        b[i] = (u8)(nat_word_get(a + (i & ~3u)) >> (24 - 8 * (i & 3)));
}

/* the model of a list, from the OBHD record at `a`: the levels' texture word, flags, switch distance and display list */
static inline void nat_glue_model(NlModel *m, u32 a)
{
    u32 w;
    s32 k;

    memset(m, 0, sizeof *m);
    m->radius = 0;
    w = nat_word_get(a + 0x14);
    m->spare = (u16)(w >> 16);
    m->nlevels = (s16)w;
    for (k = 0; k < 4; k++) {
        u32 tf = nat_word_get(a + 0x18 + 16u * (u32)k);
        u32 d = nat_word_get(a + 0x1C + 16u * (u32)k);
        u32 dl = nat_word_get(a + 0x20 + 16u * (u32)k);
        u32 vt = nat_word_get(a + 0x24 + 16u * (u32)k);

        m->level[k].tex = (u16)(tf >> 16);
        m->level[k].flags = (u16)tf;
        memcpy(&m->level[k].dist, &d, 4);
        m->level[k].dl = dl != 0 ? (u8 *)nat_map_host(dl) : NULL;
        m->level[k].raw_dl = dl;
        m->level[k].raw_vtx = vt;
    }
}

/* an array of records of a list as one foreign object (N64 stride, host stride); the pointer word is put back at close */
static inline void *nat_scene_array(NatScene *s, void **slot, s32 count, u32 n64_stride, u32 host_stride, void (*fill)(void *, u32))
{
    u32 base = nat_map_n64(*slot);
    u8 *h;
    s32 i;

    if (base == 0 || count <= 0)
        return *slot;
    h = (u8 *)calloc((size_t)count, host_stride);
    for (i = 0; i < count; i++)
        fill(h + (size_t)i * host_stride, base + n64_stride * (u32)i);
    nat_foreign_add(base, n64_stride * (u32)count, h, host_stride * (u32)count, n64_stride, host_stride, "scene array");
    s->alloc[s->nalloc++] = h;
    nat_scene_fix(s, slot, base);
    *slot = h;
    return h;
}

static void nat_fill_model(void *h, u32 a) { nat_glue_model((NlModel *)h, a); }

/* a node record the image has words for: a free node has id 0xFFFF, an untouched one is all zero (the call never reads the node count word, so the pool is scanned whole) */
static inline int nat_node_live(const ModelRec *n)
{
    return n->id != 0xFFFF && !(n->id == 0 && n->flags == 0);
}

/* Opens the frame block in use and the tables and nodes of the scene: the cursor words and the frame pointer become pointers into the typed frame
 * block, the model, texture and palette lists and the node records get host objects behind their pointers. */
static inline void nat_scene_open(NatScene *s)
{
    s32 i;
    u32 words = (u32)sizeof(FrameDl) / 4u;
    u32 head = (u32)sizeof(((FrameDl *)0)->head);
    u32 block = gfx_frame.block != NULL ? nat_map_n64(gfx_frame.block) : 0;
    u32 cursor = gfxp != NULL ? nat_map_n64(gfxp) : 0;

    memset(s, 0, offsetof(NatScene, alloc));
    s->nalloc = 0;
    s->nfix = 0;
    s->ncount = 0;
    s->frame = -1;
    for (i = 0; i < 2; i++)     /* the block word, the cursors: whichever the call has in the image */
        if ((block != 0 && block == nat_frame_base[i]) || (cursor - nat_frame_base[i] < (u32)sizeof(FrameDl))
            || (gfx_frame.mtx_cursor - nat_frame_base[i] < (u32)sizeof(FrameDl)))
            s->frame = i;
    if (s->frame >= 0) {
        FrameDl *f = &frame_dl[s->frame];
        u32 w;

        s->frame_base = nat_frame_base[s->frame];
        s->snapshot = (u32 *)malloc(words * sizeof(u32));
        for (w = 0; w < words; w++) {
            u32 v = nat_word_get(s->frame_base + 4 * w);

            s->snapshot[w] = v;
            if (4 * w < head)
                nat_glue_head_set((FrameHead *)f->head, 4 * w, v);
            else {
                GfxCmd *c = &f->cmds[(4 * w - head) / 8];

                if (((4 * w - head) & 4) == 0)
                    c->w0 = v;
                else
                    c->w1 = v;
            }
        }
        nat_foreign_add(s->frame_base, (u32)sizeof *f, f, (u32)sizeof *f, 0, 0, "frame block");
        nat_scene_fix(s, (void **)&gfx_frame.block, block);
        s->fix[s->nfix - 1].pinned = 1;
        gfx_frame.block = f->head;
        if (gfxp != NULL) {
            nat_scene_fix(s, (void **)&gfxp, nat_map_n64(gfxp));
            gfxp = (GfxCmd *)nat_map_host(nat_map_n64(gfxp));
        }
        if (dl_patch != NULL) {
            u32 a = nat_map_n64(dl_patch);

            nat_scene_fix(s, (void **)&dl_patch, a);
            dl_patch = (GfxCmd *)nat_map_host(a);
        }
        /* the frame's vertex buffer (the poly list of render_view writes it; ui_frame_draw points vtx_cursor at it) */
        s->vtx_base = GFX3D_VTX_BASE + GFX3D_VTX_BYTES * (u32)s->frame;
        s->vsnapshot = (u32 *)malloc(4u * GFX3D_VTX_COUNT * sizeof(u32));
        for (w = 0; w < 4u * GFX3D_VTX_COUNT; w++) {
            u32 v = nat_word_get(s->vtx_base + 4 * w);

            s->vsnapshot[w] = v;
            nat_glue_vtx_set(&vtx_buffer[s->frame][w / 4], w % 4, v);
        }
        nat_foreign_add(s->vtx_base, GFX3D_VTX_BYTES, vtx_buffer[s->frame], (u32)sizeof vtx_buffer[s->frame], 0, 0, "vertex buffer");
        nat_scene_fix(s, (void **)&vtx_cursor, vtx_cursor != NULL ? nat_map_n64(vtx_cursor) : 0);
        if (vtx_cursor != NULL)
            vtx_cursor = (VtxRec *)nat_map_host(s->fix[s->nfix - 1].n64);
    }
    {
        /* the records the call can reach: the largest index of each list that a node (its model id, the texture of a level, the palette of a texture) names; a
         * list is registered with that many records (the original read the records it needed, so the image has no count) */
        s32 need_model[64];
        s32 need_tex[64];
        s32 need_pal[64];
        s32 j;

        memset(need_model, 0, sizeof need_model);
        memset(need_tex, 0, sizeof need_tex);
        memset(need_pal, 0, sizeof need_pal);
        for (i = 0; i < ui_sprite_list.sprite_count && i < 200; i++) {    /* the textured sprite slots (ui_frame_draw): the palette of the texture's list */
            s32 ml = input_buffer[i].model >> 10 & 63;
            u32 w;
            u32 hdr;
            s32 pi;

            if (input_buffer[i].tex == NULL || (ui_sprites[i].flags & 0x80u) || ui_sprites[i].hidden)
                continue;
            if (input_buffer[i].pal != NULL)
                continue;
            w = nat_map_n64(input_buffer[i].tex);
            hdr = nat_word_get(w + 0x14);
            pi = (s16)hdr;
            if (pi >= 0 && pi + 1 > need_pal[ml])
                need_pal[ml] = pi + 1;
            else if (pi < 0 && ((hdr >> 16) & 255u) != 0 && ((hdr >> 16) & 255u) != 3u && need_pal[ml] < 1)
                need_pal[ml] = 1;
        }
        for (i = 0; i < prim_pool.count && i < 200; i++) {     /* the textured poly records: the texture each names and its palette */
            const PolyRecord *p = &poly_records[i];
            s32 tl = p->parameter >> 10 & 63;
            s32 ti = p->parameter & 1023;
            u32 tbase;

            if (p->count == 0 || !(p->flags & 1024u))
                continue;
            if (ti + 1 > need_tex[tl])
                need_tex[tl] = ti + 1;
            tbase = texture_tabs[tl].first != NULL ? nat_map_n64(texture_tabs[tl].first) : 0;
            if (tbase != 0) {
                s32 pi = (s16)nat_word_get(tbase + 36u * (u32)ti + 0x14);

                if (pi >= 0 && pi + 1 > need_pal[tl])
                    need_pal[tl] = pi + 1;
            }
        }
        for (i = 0; i < 600; i++) {
            const ModelRec *n = &models[i];
            s32 list;
            s32 index;
            u32 mbase;

            if (!nat_node_live(n))
                continue;
            list = n->id >> 10;
            index = n->id & 1023;
            if (index + 1 > need_model[list])
                need_model[list] = index + 1;
            for (j = 0; j < 4; j++)                 /* the node's own textures: their palettes */
                if (n->tex[j] != NULL) {
                    s32 pi = (s16)nat_word_get(nat_map_n64(n->tex[j]) + 0x14);

                    if (pi >= 0 && pi + 1 > need_pal[list])
                        need_pal[list] = pi + 1;
                }
            mbase = model_tabs[list].ptr != NULL ? nat_map_n64(model_tabs[list].ptr) : 0;
            for (j = 0; mbase != 0 && j < 4; j++) { /* the levels' own textures: their list, index and palette */
                u32 tf = nat_word_get(mbase + 88u * (u32)index + 0x18 + 16u * (u32)j);

                if (tf & 0x8000u) {
                    s32 own = (s32)(tf >> 16);
                    s32 tl = own >> 10 & 63;
                    s32 ti = own & 1023;
                    u32 tbase = texture_tabs[tl].first != NULL ? nat_map_n64(texture_tabs[tl].first) : 0;

                    if (ti + 1 > need_tex[tl])
                        need_tex[tl] = ti + 1;
                    if (tbase != 0) {
                        s32 pi = (s16)nat_word_get(tbase + 36u * (u32)ti + 0x14);

                        if (pi >= 0 && pi + 1 > need_pal[list])
                            need_pal[list] = pi + 1;
                    }
                }
            }
        }
        for (i = 0; i < 64; i++) {
            if (need_model[i] > 0 && model_tabs[i].ptr != NULL) {
                nat_scene_count(s, &model_tabs[i].count, need_model[i]);
                nat_scene_array(s, (void **)&model_tabs[i].ptr, need_model[i], 88, (u32)sizeof(NlModel), nat_fill_model);
            }
            if (need_pal[i] > 0 && palette_tabs[i].pal != NULL) {
                nat_scene_count(s, &palette_tabs[i].count, need_pal[i]);
                nat_scene_array(s, (void **)&palette_tabs[i].pal, need_pal[i], 24, (u32)sizeof(NlPalette), nat_fill_palette);
            }
            if (need_tex[i] > 0 && texture_tabs[i].first != NULL) {
                nat_scene_count(s, &texture_tabs[i].count, need_tex[i]);
                nat_scene_array(s, (void **)&texture_tabs[i].first, need_tex[i], 36, (u32)sizeof(NlTexture), nat_fill_tex);
            }
        }
    }
    for (i = 0; i < 4; i++) {           /* the cameras' viewport and scissor records (render_view) */
        ViewDesc *c = &view_projections[i];

        if (c->first != NULL)
            c->first = (Vp16 *)nat_scene_obj(s, (void **)&c->first, 16, (u32)sizeof(Vp16), nat_fill_vp16);
        if (c->bounds != NULL)
            c->bounds = (Rect16 *)nat_scene_obj(s, (void **)&c->bounds, 8, (u32)sizeof(Rect16), nat_fill_rect16);
    }
    for (i = 0; i < 600; i++) {
        ModelRec *n = &models[i];
        s32 k;

        if (!nat_node_live(n))
            continue;
        for (k = 0; k < 4; k++)
            if (n->tex[k] != NULL)
                n->tex[k] = (NlTexture *)nat_scene_obj(s, (void **)&n->tex[k], 36, (u32)sizeof(NlTexture), nat_fill_tex);
        if (n->obj != NULL)
            n->obj = (Xform *)nat_scene_obj(s, (void **)&n->obj, 48, (u32)sizeof(Xform), nat_fill_xform);
        if (n->rect != NULL)
            n->rect = (DlRect *)nat_scene_obj(s, (void **)&n->rect, 8, (u32)sizeof(DlRect), nat_fill_rect);
        if (n->clip != NULL)
            n->clip = (DlRect *)nat_scene_obj(s, (void **)&n->clip, 8, (u32)sizeof(DlRect), nat_fill_rect);
        if (n->pal != NULL)
            n->pal = (NlPalette *)nat_scene_obj(s, (void **)&n->pal, 24, (u32)sizeof(NlPalette), nat_fill_palette);
    }
    /* the texture the renderer loaded last (gfx_state.last_texture): the call sets it to a record of a texture list made above, so at close it is put back
     * like the list pointers, as the record's address (the original keeps the address; close takes the address of what the word names then) */
    nat_scene_fix(s, (void **)&gfx_state.last_texture, 0);
}

/* Puts the frame block's changes into the image, the pointer words back to the address tokens, and frees the host objects. */
static inline void nat_scene_close(NatScene *s)
{
    s32 i;

    for (i = 0; i < s->nfix; i++)       /* what each pointer word names now (the cursors moved) */
        if (!s->fix[i].pinned)
            s->fix[i].n64 = *s->fix[i].slot != NULL ? nat_map_n64(*s->fix[i].slot) : 0;
    for (i = 0; i < s->nalloc; i++)
        nat_foreign_remove(s->alloc[i]);
    if (s->frame >= 0) {            /* the block is no foreign object while its words go to the image (a foreign run would keep them) */
        FrameDl *f = &frame_dl[s->frame];
        u32 words = (u32)sizeof *f / 4u;
        u32 head = (u32)sizeof f->head;
        u32 w;

        nat_foreign_remove(f);
        nat_foreign_remove(vtx_buffer[s->frame]);
        for (w = 0; w < 4u * GFX3D_VTX_COUNT; w++) {
            u32 v = nat_glue_vtx_get(&vtx_buffer[s->frame][w / 4], w % 4);

            if (v != s->vsnapshot[w])
                nat_word_put(s->vtx_base + 4 * w, v);
        }
        free(s->vsnapshot);
        for (w = 0; w < words; w++) {
            u32 v;

            if (4 * w < head)
                v = nat_glue_head_get((const FrameHead *)f->head, 4 * w);
            else {
                const GfxCmd *c = &f->cmds[(4 * w - head) / 8];

                v = ((4 * w - head) & 4) == 0 ? c->w0 : c->w1;
            }
            if (v != s->snapshot[w])
                nat_word_put(s->frame_base + 4 * w, v);
        }
    }
    for (i = s->nfix - 1; i >= 0; i--)
        *s->fix[i].slot = nat_map_host(s->fix[i].n64);
    for (i = 0; i < s->ncount; i++)
        *s->count[i].slot = s->count[i].old;
    for (i = 0; i < s->nalloc; i++)
        free(s->alloc[i]);
    free(s->snapshot);
}

/* The cursor word of a call: the renderer's own (gfxp, the state word) or a word of the caller's frame, as a pointer to a GfxCmd pointer. */
static inline GfxCmd **nat_scene_cursor(u32 word, GfxCmd **local)
{
    if (word == 0x801497C8u)
        return &gfxp;
    *local = (GfxCmd *)nat_map_host(nat_word_get(word));
    return local;
}

/* the image and palette records the sprite slots name: the texture and palette records of a textured slot, the colour of a filled one (ui_frame_draw) */
static inline void nat_scene_sprites(NatScene *s)
{
    s32 i;

    for (i = 0; i < ui_sprite_list.sprite_count && i < 200; i++) {
        const input_buffer_t *e = &input_buffer[i];

        if ((ui_sprites[i].flags & 0x80u) || ui_sprites[i].hidden)
            continue;
        if (e->tex != NULL) {
            nat_scene_at(s, nat_map_n64(e->tex), 36, (u32)sizeof(NlTexture), nat_fill_tex);
            if (e->pal != NULL)
                nat_scene_at(s, nat_map_n64(e->pal), 24, (u32)sizeof(NlPalette), nat_fill_palette);
        } else if (e->pal != NULL) {
            nat_scene_at(s, nat_map_n64(e->pal), 8, 8, nat_fill_bytes8);
        }
    }
}

static inline void nat_scene_cursor_close(u32 word, GfxCmd **local)
{
    if (word != 0x801497C8u && nat_word_get(word) != nat_map_n64(*local))
        nat_word_put(word, nat_map_n64(*local));
}


#endif
