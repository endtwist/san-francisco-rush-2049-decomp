/* gamecore/render/rdl_obj.c — map drawn streams back to OBHD object names
 * and LOD slots (docs/056 sec. 9 per-object model substitution).
 *
 * Phase-1 method (V1): scan the RDRAM image for OBHD-shaped records
 * (docs/017/025/050: 88-byte entries, NUL-terminated [A-Z0-9_]{2,15} name
 * overlaying +0x0C, +0x10 f32 radius, LOD records of 16 B from +0x1C =
 * f32 switch distance, u32 stream, u32 vertex pool, u32 flags). A frame-DL
 * G_DL whose target equals a LOD stream is attributed to that object/LOD.
 * Phase 2: draw-driver identity. A decompiled draw driver supplies
 * RdlParams.objmap (stream -> model record + level). Today that is the track
 * scene (rdl_driver.c: scene nodes + model tables, the data the decompiled
 * LOD select 0x8009C8F0 front half / gamecore/track reads). Note: 0x800992AC
 * is NOT track_render (docs/041, docs/044: it is a thread entry). Streams of
 * drivers whose DL emission is not decompiled yet (cars 0x800A6404, wheels
 * 0x800A6BE4, HUD 3D icons, props) still come from the OBHD scan, which is
 * labelled scaffolding (RDL_OBJSRC_SCAN; removal item in docs/065 sec. 11).
 */
#include "rdl.h"
#include "rdl_internal.h"

#include <stdlib.h>
#include <string.h>

struct RdlObjIndex {
    uint32_t n;
    struct { uint32_t stream; int32_t obj, lod; } *e;
};

static int name_ok(const uint8_t *p, size_t avail, char out[16])
{
    size_t i = 0;
    while (i < 16 && i < avail && p[i]) {
        uint8_t ch = p[i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_')) return 0;
        out[i] = (char)ch;
        i++;
    }
    if (i < 2 || i >= 16 || i >= avail || p[i] != 0) return 0;
    out[i] = 0;
    return 1;
}

static int first_op_ok(uint8_t op)
{
    switch (op) {
    case 0x01: case 0xDE: case 0xD7: case 0xD9: case 0xE2: case 0xE3: case 0xE7:
    case 0xFC: case 0xE0: case 0x05: case 0x06: case 0xDF: case 0xFD: case 0xFA: case 0xFB:
        return 1;
    default:
        return 0;
    }
}

static uint32_t be32(const uint8_t *r, uint32_t size, uint32_t a)
{
    a &= 0x00FFFFFFu;
    if (a + 4 > size) return 0;
    return ((uint32_t)r[a] << 24) | ((uint32_t)r[a + 1] << 16) | ((uint32_t)r[a + 2] << 8) | r[a + 3];
}

uint32_t rdl_scan_objects(const uint8_t *r, uint32_t size, RdlFrame *f)
{
    uint32_t found = 0;
    uint32_t lo = 0x100000, hi = size > 0x800000 ? 0x800000 : size;
    for (uint32_t e = lo; e + 88 <= hi; e += 4) {
        char nm[16];
        if (!name_ok(r + e, hi - e, nm)) continue;
        uint32_t s0 = be32(r, size, e + 0x20);
        if ((s0 >> 24) != 0x80 || (s0 & 7) || (s0 & 0x00FFFFFFu) + 8 > size) continue;
        if (!first_op_ok(r[s0 & 0x00FFFFFFu])) continue;
        uint32_t pool = be32(r, size, e + 0x24);
        if ((pool >> 24) != 0x80) continue;
        if (f->nobjects >= f->cap_objects) {
            uint32_t n = f->cap_objects ? f->cap_objects * 2 : 256;
            RdlObject *no = realloc(f->objects, n * sizeof *no);
            if (!no) break;
            f->objects = no; f->cap_objects = n;
        }
        RdlObject *o = &f->objects[f->nobjects++];
        memset(o, 0, sizeof *o);
        memcpy(o->name, nm, sizeof o->name);
        o->entry = 0x80000000u | e;
        o->source = RDL_OBJSRC_SCAN;
        for (int li = 0; li < 4; li++) {
            uint32_t off = 0x20 + 16u * li;
            if (off + 8 > 88) break;
            uint32_t cmds = be32(r, size, e + off);
            if ((cmds >> 24) != 0x80 || (cmds & 7) || !first_op_ok(r[cmds & 0x00FFFFFFu])) {
                if (li > 0) break;
            }
            o->cmds[li] = cmds;
            uint32_t d = be32(r, size, e + off - 4);
            float fd; memcpy(&fd, &d, 4);
            o->dist[li] = fd;
        }
        found++;
        e += 84;          /* records are 88 B; skip the rest of this one */
    }
    return found;
}

/* Objects from a draw-driver map (RdlParams.objmap): one RdlObject per model
 * record, name read from the record. Streams a driver names win over the
 * scan (the scan's entry for the same record is dropped). */
static int add_map_objects(RdlFrame *f, const uint8_t *r, uint32_t size, const RdlObjMapEntry *m, uint32_t n)
{
    int added = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t rec = m[i].record | 0x80000000u;
        int32_t oi = -1;
        for (uint32_t k = 0; k < f->nobjects; k++)
            if (f->objects[k].entry == rec) { oi = (int32_t)k; break; }
        if (oi >= 0 && (uint8_t)m[i].source > f->objects[oi].source) {
            /* upgrade to the stronger provenance (emit > driver tables > scan);
             * rebuild its LODs */
            memset(f->objects[oi].cmds, 0, sizeof f->objects[oi].cmds);
            f->objects[oi].source = (uint8_t)m[i].source;
        }
        if (oi < 0) {
            if (f->nobjects >= f->cap_objects) {
                uint32_t nc = f->cap_objects ? f->cap_objects * 2 : 256;
                RdlObject *no = realloc(f->objects, nc * sizeof *no);
                if (!no) return added;
                f->objects = no; f->cap_objects = nc;
            }
            oi = (int32_t)f->nobjects++;
            RdlObject *o = &f->objects[oi];
            memset(o, 0, sizeof *o);
            o->entry = rec;
            o->source = (uint8_t)m[i].source;
            uint32_t a = rec & 0x00FFFFFFu;
            for (int c = 0; c < 15 && a + c < size && r[a + c]; c++) o->name[c] = (char)r[a + c];
            added++;
        }
        if (m[i].lod >= 0 && m[i].lod < 8) {
            RdlObject *o = &f->objects[oi];
            o->cmds[m[i].lod] = m[i].stream | 0x80000000u;
            uint32_t d = be32(r, size, rec + 0x0C + 16u * (uint32_t)m[i].lod);
            memcpy(&o->dist[m[i].lod], &d, 4);
        }
    }
    return added;
}

void rdl_object_apply_map(RdlCtx *c, const RdlObjMapEntry *m, uint32_t n)
{
    add_map_objects(c->f, c->ram, c->size, m, n);
}

static int cmp_stream(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}

void rdl_object_index_build(RdlCtx *c)
{
    RdlFrame *f = c->f;
    RdlObjIndex *ix = calloc(1, sizeof *ix);
    if (!ix) return;
    ix->e = calloc(f->nobjects * 8 + 1, sizeof *ix->e);
    if (!ix->e) { free(ix); return; }
    for (uint32_t i = 0; i < f->nobjects; i++)
        for (int l = 0; l < 8; l++)
            if (f->objects[i].cmds[l]) {
                ix->e[ix->n].stream = f->objects[i].cmds[l] & 0x00FFFFFFu;
                ix->e[ix->n].obj = (int32_t)i;
                ix->e[ix->n].lod = l;
                ix->n++;
            }
    qsort(ix->e, ix->n, sizeof *ix->e, cmp_stream);
    /* duplicate streams: prefer driver provenance (stable: keep first otherwise) */
    uint32_t w = 0;
    for (uint32_t i = 0; i < ix->n; i++) {
        if (w && ix->e[w - 1].stream == ix->e[i].stream) {
            /* provenance rank: emit (3) > driver tables (2) > scan (1) */
            if (f->objects[ix->e[i].obj].source > f->objects[ix->e[w - 1].obj].source) ix->e[w - 1] = ix->e[i];
            continue;
        }
        ix->e[w++] = ix->e[i];
    }
    ix->n = w;
    c->objidx = ix;
}

int rdl_object_lookup(const RdlCtx *c, uint32_t stream, int32_t *obj, int32_t *lod)
{
    const RdlObjIndex *ix = c->objidx;
    if (!ix || !ix->n) return 0;
    stream &= 0x00FFFFFFu;
    uint32_t lo = 0, hi = ix->n;
    while (lo < hi) {
        uint32_t m = (lo + hi) / 2;
        if (ix->e[m].stream < stream) lo = m + 1; else hi = m;
    }
    if (lo < ix->n && ix->e[lo].stream == stream) {
        *obj = ix->e[lo].obj; *lod = ix->e[lo].lod;
        return 1;
    }
    return 0;
}

void rdl_ctx_free(RdlCtx *c)
{
    if (!c) return;
    if (c->objidx) { free(c->objidx->e); free(c->objidx); }
    free(c);
}
