/*
 * nl_formats.c -- strings, font metrics, level placement, road, route, MusyX data, songs and samples:
 * parse into native structs and serialize back (nl_formats.h).
 *
 * Each loader reads the pristine file, moves the bytes it understands into typed fields (they leave the blob)
 * and keeps the rest as the blob. Serializing writes the blob, then every typed field. Offsets inside a file
 * that the game turns into addresses with a second-stage loader are held as pointers here; the "loaded" form
 * writes the offsets, the final form the N64 addresses.
 *
 * Original second-stage code (the final forms):
 *   strings    lang_text_parse 0x800A4E58   adds the block address to the pointers of tables 0, 2 and 5
 *   placement  race_load_venue 0x800BB9B0   res_chunks_init, then WHDR entry pointers
 *   route      road_data_load 0x800BAAA0    stores each section's point-array address in its record
 *   sdir       audio_init 0x800A5D34 (sndInit) writes the cartridge address of each sample
 *   proj       audio_init                   sets byte 9 of each SFX entry to 0x1F
 */
#include "nl_internal.h"
#include <stdlib.h>

#define NEED(c, m)       \
    do {                 \
        if (!(c)) {      \
            *err = (m);  \
            return -1;   \
        }                \
    } while (0)

static void *typed(NlRes *r, const u8 *f, const char *what, u32 off, u32 count, u32 stride, u32 nstride,
                   void (*rd)(void *, const u8 *), void (*wr)(const void *, u8 *), const char **err)
{
    void *a;
    *err = NULL;
    a = nl_arr_add(r, f, what, off, count, stride, nstride, rd, wr, err);
    return a;
}

#define FMT_DATA(T, r) ((T *)(r)->data)

/* ==== strings ======================================================================================== */
static int strings_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlStrings *s = (NlStrings *)nl_alloc(sizeof *s);
    static const int isptr[6] = { 1, 0, 1, 0, 0, 1 };
    void **pp[6] = { 0 };
    u32 p = 0;
    r->data = s;
    nl_blob_start(r, f, size);
    for (int t = 0; t < 6; t++) {
        u32 c, pad;
        NEED(p + 4 <= size, "strings: table header past the end");
        c = nl_be32(f + p);
        NEED(c < 100000, "strings: absurd count");
        s->n[t] = c;
        s->noff[t] = p;
        nl_typed_mark(r, p, 4);
        p += 4;
        pad = (c + 1) & ~1u;
        if (isptr[t]) {
            NEED((u64)p + 4ull * c <= size, "strings: pointer table past the end");
            pp[t] = (void **)(uintptr_t)(size_t)p;   /* resolved below, once every table is registered */
            p += 4 * c;
        } else {
            NEED((u64)p + 2ull * pad <= size, "strings: value table past the end");
            void *a = typed(r, f, "strings values", p, pad, 2, 2, nl_rd_u16, nl_wr_u16, err);
            NEED(!*err, "strings: value table");
            if (t == 1) s->t1 = (u16 *)a;
            if (t == 3) s->t3 = (u16 *)a;
            if (t == 4) s->t4 = (u16 *)a;
            p += 2 * pad;
        }
    }
    /* pointer tables: their targets are in the string pool (the blob) */
    for (int t = 0; t < 6; t++) {
        if (!isptr[t])
            continue;
        u32 off = (u32)(uintptr_t)pp[t];
        void **a = nl_parr_add(r, f, "strings pointers", off, s->n[t], 0, 1);
        if (t == 0) s->t0 = (const char **)a;
        if (t == 2) s->t2 = (const char **)a;
        if (t == 5) s->t5 = (const char **)a;
    }
    return 0;
}
static size_t strings_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const NlStrings *s = FMT_DATA(NlStrings, r);
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    for (int t = 0; t < 6; t++) nl_put32(out + s->noff[t], s->n[t]);
    nl_arrs_write(r, out);
    nl_parrs_write(r, out, final);
    return r->size;
}
static void generic_release(NlRes *r) { free(r->data); r->data = NULL; }
const NlFmtOps nl_ops_strings = { NL_FMT_STRINGS, "strings", strings_load, strings_serialize, generic_release };
const NlStrings *nl_res_strings(const NlRes *r) { return r->ops == &nl_ops_strings ? (const NlStrings *)r->data : NULL; }

/* ==== font metrics =================================================================================== */
static int font_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlFontMetrics *m = (NlFontMetrics *)nl_alloc(sizeof *m);
    u32 count, rem;
    r->data = m;
    nl_blob_start(r, f, size);
    NEED(size >= NL_FONTHDR_SIZE, "fontmetrics: shorter than its header");
    nl_FontHdr_read(&m->hdr, f);
    nl_typed_mark(r, 0, NL_FONTHDR_SIZE);
    count = m->hdr.table_count;
    NEED(NL_FONTHDR_SIZE + (u64)count * NL_FONTGLYPH_SIZE <= size, "fontmetrics: glyph table past the end");
    m->glyph = (NlFontGlyph *)typed(r, f, "font glyphs", NL_FONTHDR_SIZE, count, NL_FONTGLYPH_SIZE, sizeof(NlFontGlyph),
                                    nl_FontGlyph_read, nl_FontGlyph_write, err);
    NEED(!*err, "fontmetrics: glyph table");
    rem = (u32)(size - NL_FONTHDR_SIZE - (size_t)count * NL_FONTGLYPH_SIZE);
    if (count && rem == count * count) {
        m->kern = (u8 *)typed(r, f, "font kerning", NL_FONTHDR_SIZE + count * NL_FONTGLYPH_SIZE, rem, 1, 1, nl_rd_u8, nl_wr_u8, err);
        m->nkern = rem;
    }
    return 0;
}
static size_t font_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const NlFontMetrics *m = FMT_DATA(NlFontMetrics, r);
    (void)final;
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    nl_FontHdr_write(&m->hdr, out);
    nl_arrs_write(r, out);
    return r->size;
}
const NlFmtOps nl_ops_fontmetrics = { NL_FMT_FONT_METRICS, "fontmetrics", font_load, font_serialize, generic_release };
const NlFontMetrics *nl_res_fontmetrics(const NlRes *r) { return r->ops == &nl_ops_fontmetrics ? (const NlFontMetrics *)r->data : NULL; }

/* ==== placement ====================================================================================== */
static int place_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlPlacement *s = (NlPlacement *)nl_alloc(sizeof *s);
    u32 eo, cnt, off[16], whdr = 0, whdr_aux = 0;
    int have[4] = { 0 };
    u32 head_ptr_words[64];
    r->data = s;
    nl_blob_start(r, f, size);
    NEED(size >= 8, "placement: shorter than its header");
    eo = nl_be32(f);
    cnt = nl_be32(f + 4);
    NEED(!(eo & 0x80000000u) && cnt <= 16 && (u64)eo + 12ull * cnt <= size, "placement: chunk table outside the file");
    s->nchunks = (int)cnt;
    s->chunks = (NlChunk *)nl_alloc(sizeof(NlChunk) * (cnt ? cnt : 1));
    nl_typed_mark(r, 0, 8);
    nl_typed_mark(r, eo, 12 * cnt);
    nl_map_add_array(&r->map, r->p.base + eo, 12, s->chunks, sizeof(NlChunk), cnt, "chunk table");
    for (u32 i = 0; i < cnt; i++) {
        const u8 *e = f + eo + 12 * i;
        memcpy(s->chunks[i].tag, e, 4);
        off[i] = nl_be32(e + 4);
        s->chunks[i].aux = nl_be32(e + 8);
        NEED(off[i] <= size, "placement: chunk offset outside the file");
        if (!memcmp(e, "WHDR", 4)) { whdr = off[i]; whdr_aux = s->chunks[i].aux; have[0] = 1; }
        if (!memcmp(e, "WOBJ", 4)) {
            s->nwobj = (int)s->chunks[i].aux;
            s->wobj = (NlWObj *)typed(r, f, "WOBJ", off[i], s->chunks[i].aux, NL_WOBJ_SIZE, sizeof(NlWObj), nl_WObj_read, nl_WObj_write, err);
            NEED(!*err, "placement: WOBJ"); have[1] = 1;
        }
        if (!memcmp(e, "GTLD", 4)) {
            s->ngtld = (int)s->chunks[i].aux;
            s->gtld = (u32 *)typed(r, f, "GTLD", off[i], s->chunks[i].aux, 4, 4, nl_rd_u32, nl_wr_u32, err);
            NEED(!*err, "placement: GTLD"); have[2] = 1;
        }
        if (!memcmp(e, "GDAT", 4)) {
            s->ngdat = (int)s->chunks[i].aux;
            s->gdat = (NlGCell *)typed(r, f, "GDAT", off[i], s->chunks[i].aux, NL_GCELL_SIZE, sizeof(NlGCell), nl_GCell_read, nl_GCell_write, err);
            NEED(!*err, "placement: GDAT"); have[3] = 1;
        }
    }
    NEED(have[0] && have[1] && have[2] && have[3], "placement: WHDR/WOBJ/GTLD/GDAT missing");
    NEED(whdr_aux >= 4 && (u64)whdr + whdr_aux <= size, "placement: WHDR outside the file");
    s->nhead = nl_be32(f + whdr);
    NEED(s->nhead <= 64 && whdr_aux == 4 + 20 * s->nhead, "placement: WHDR size is not 4 + 20 * count");
    nl_typed_mark(r, whdr, 4);
    s->head = (NlWorldHead *)nl_alloc(sizeof(NlWorldHead) * (s->nhead ? s->nhead : 1));
    for (u32 i = 0; i < s->nhead; i++) {
        const u8 *e = f + whdr + 4 + 20 * i;
        head_ptr_words[i] = nl_be32(e);
        memcpy(s->head[i].name, e + 4, 16);
    }
    nl_typed_mark(r, whdr + 4, 20 * s->nhead);
    if (s->nhead)
        nl_map_add_array(&r->map, r->p.base + whdr + 4, 20, s->head, sizeof(NlWorldHead), s->nhead, "WHDR");
    /* pointers */
    for (u32 i = 0; i < cnt; i++) {
        s->chunks[i].data = nl_ptr_from(r, off[i]);
        r->nptr++;
    }
    for (u32 i = 0; i < s->nhead; i++) {
        s->head[i].objs = (NlWObj *)nl_ptr_from(r, head_ptr_words[i]);
        r->nptr++;
    }
    return 0;
}
static size_t place_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const NlPlacement *s = FMT_DATA(NlPlacement, r);
    u32 eo = nl_ptr_word(r, s->chunks, 0), whdr = 0;
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    nl_put32(out, nl_ptr_word(r, s->chunks, final));
    nl_put32(out + 4, (u32)s->nchunks);
    for (int i = 0; i < s->nchunks; i++) {
        u8 *e = out + eo + 12 * i;
        memcpy(e, s->chunks[i].tag, 4);
        nl_put32(e + 4, nl_ptr_word(r, s->chunks[i].data, final));
        nl_put32(e + 8, s->chunks[i].aux);
        if (!memcmp(s->chunks[i].tag, "WHDR", 4))
            whdr = nl_ptr_word(r, s->chunks[i].data, 0);
    }
    nl_put32(out + whdr, s->nhead);
    for (u32 i = 0; i < s->nhead; i++) {
        u8 *e = out + whdr + 4 + 20 * i;
        nl_put32(e, nl_ptr_word(r, s->head[i].objs, final));
        memcpy(e + 4, s->head[i].name, 16);
    }
    nl_arrs_write(r, out);
    return r->size;
}
static void place_release(NlRes *r)
{
    NlPlacement *s = (NlPlacement *)r->data;
    if (!s) return;
    free(s->chunks);
    free(s->head);
    free(s);
    r->data = NULL;
}
const NlFmtOps nl_ops_placement = { NL_FMT_PLACEMENT, "placement", place_load, place_serialize, place_release };
const NlPlacement *nl_res_placement(const NlRes *r) { return r->ops == &nl_ops_placement ? (const NlPlacement *)r->data : NULL; }

/* ==== road =========================================================================================== */
static int road_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlRoad *s = (NlRoad *)nl_alloc(sizeof *s);
    u32 o = NL_ROADHEADER_SIZE, at[7];
    r->data = s;
    nl_blob_start(r, f, size);
    NEED(size >= o, "road: shorter than its header");
    nl_RoadHeader_read(&s->hdr, f);
    nl_typed_mark(r, 0, o);
    const u16 *c = s->hdr.count;
    at[0] = o;
    s->seg = (NlRoadSeg *)typed(r, f, "road segments", o, c[0], NL_ROADSEG_SIZE, sizeof(NlRoadSeg), nl_RoadSeg_read, nl_RoadSeg_write, err);
    NEED(!*err, "road: segments"); o += c[0] * NL_ROADSEG_SIZE;
    at[1] = o;
    s->node = (NlRoadNode *)typed(r, f, "road nodes", o, c[1], NL_ROADNODE_SIZE, sizeof(NlRoadNode), nl_RoadNode_read, nl_RoadNode_write, err);
    NEED(!*err, "road: nodes"); o += c[1] * NL_ROADNODE_SIZE;
    at[2] = o;
    s->poly = (NlRoadPoly *)typed(r, f, "road polys", o, c[2], NL_ROADPOLY_SIZE, sizeof(NlRoadPoly), nl_RoadPoly_read, nl_RoadPoly_write, err);
    NEED(!*err, "road: polys"); o += c[2] * NL_ROADPOLY_SIZE;
    at[3] = o;
    s->vert = (NlRoadVert *)typed(r, f, "road vertices", o, c[3], NL_ROADVERT_SIZE, sizeof(NlRoadVert), nl_RoadVert_read, nl_RoadVert_write, err);
    NEED(!*err, "road: vertices"); o += c[3] * NL_ROADVERT_SIZE;
    at[4] = o;
    s->mover = (NlRoadMover *)typed(r, f, "road movers", o, c[4], NL_ROADMOVER_SIZE, sizeof(NlRoadMover), nl_RoadMover_read, nl_RoadMover_write, err);
    NEED(!*err, "road: movers"); o += c[4] * NL_ROADMOVER_SIZE;
    NEED((u64)o + c[5] + s->hdr.polylist_bytes <= size, "road: the lists run past the end");
    at[5] = o;
    o += c[5];
    at[6] = o;
    /* an empty table still has an address (the arenas have no segments or movers): where it would start */
    if (!s->seg) s->seg = (NlRoadSeg *)nl_ptr_from(r, at[0]);
    if (!s->node) s->node = (NlRoadNode *)nl_ptr_from(r, at[1]);
    if (!s->poly) s->poly = (NlRoadPoly *)nl_ptr_from(r, at[2]);
    if (!s->vert) s->vert = (NlRoadVert *)nl_ptr_from(r, at[3]);
    if (!s->mover) s->mover = (NlRoadMover *)nl_ptr_from(r, at[4]);
    s->vidx = nl_ptr_from(r, at[5]);
    s->polylists = nl_ptr_from(r, at[6]);
    return 0;
}
static size_t road_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const NlRoad *s = FMT_DATA(NlRoad, r);
    (void)final;
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    nl_RoadHeader_write(&s->hdr, out);
    nl_arrs_write(r, out);
    return r->size;
}
const NlFmtOps nl_ops_road = { NL_FMT_ROAD, "road", road_load, road_serialize, generic_release };
const NlRoad *nl_res_road(const NlRes *r) { return r->ops == &nl_ops_road ? (const NlRoad *)r->data : NULL; }

/* ==== route ========================================================================================== */
typedef struct RouteInternal {
    NlRoute  route;
    u32      sec_off[10];      /* file offset of each section's points */
    u32      path_off[4];      /* file offset of each path's header */
    u32      count2_off;
    u32      nsec_alloc;
} RouteInternal;

static int route_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    RouteInternal *ri = (RouteInternal *)nl_alloc(sizeof *ri);
    NlRoute *s = &ri->route;
    u32 p;
    r->data = ri;
    nl_blob_start(r, f, size);
    NEED(size >= 828, "route: shorter than the checkpoint header and the net header");
    for (int i = 0; i < 6; i++) s->gate_hdr[i] = (s16)nl_be16(f + 2 * i);
    for (int k = 0; k < 10; k++)
        for (int i = 0; i < 40; i++) s->gate_sec[k][i] = (s16)nl_be16(f + 12 + 80 * k + 2 * i);
    nl_typed_mark(r, 0, 812);
    nl_RouteNet_read(&s->net, f + 812);
    nl_typed_mark(r, 812, NL_ROUTENET_SIZE);
    NEED(s->net.sections <= 10, "route: more than ten sections");
    p = 828;
    s->sec = (NlRouteSection *)typed(r, f, "route sections", p, s->net.sections, NL_ROUTESECTION_SIZE, sizeof(NlRouteSection),
                                     nl_RouteSection_read, nl_RouteSection_write, err);
    NEED(!*err, "route: sections");
    p += s->net.sections * NL_ROUTESECTION_SIZE;
    NEED(p + 2 <= size, "route: count word past the end");
    s->count2 = nl_be16(f + p);
    ri->count2_off = p;
    nl_typed_mark(r, p, 2);
    p += 2;
    s->net_points = (NlRoutePt6 *)typed(r, f, "route net points", p, s->net.point_count, 6, sizeof(NlRoutePt6), nl_RoutePt6_read, nl_RoutePt6_write, err);
    NEED(!*err, "route: net points");
    p += 6u * s->net.point_count;
    for (u32 k = 0; k < s->net.sections; k++) {
        ri->sec_off[k] = p;
        (void)typed(r, f, "route section points", p, s->sec[k].npoints, 6, sizeof(NlRoutePt6), nl_RoutePt6_read, nl_RoutePt6_write, err);
        NEED(!*err, "route: section points");
        p += 6u * s->sec[k].npoints;
    }
    s->sec_points = (NlRoutePt6 **)nl_alloc(sizeof(void *) * (s->net.sections ? s->net.sections : 1));
    for (int i = 0; i < 4; i++) {
        NEED(p + 8 <= size, "route: path header past the end");
        ri->path_off[i] = p;
        nl_RoutePathHdr_read(&s->path[i].hdr, f + p);
        nl_typed_mark(r, p, 8);
        p += 8;
        s->path[i].pts = (NlRoutePt8 *)typed(r, f, "route path points", p, s->path[i].hdr.count, 8, sizeof(NlRoutePt8), nl_RoutePt8_read, nl_RoutePt8_write, err);
        NEED(!*err, "route: path points");
        p += 8u * s->path[i].hdr.count;
    }
    NEED(p <= size, "route: past the end");
    for (u32 k = 0; k < s->net.sections; k++) {
        s->sec_points[k] = (NlRoutePt6 *)nl_ptr_from(r, ri->sec_off[k]);
        r->nptr++;
    }
    return 0;
}
static size_t route_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const RouteInternal *ri = (const RouteInternal *)r->data;
    const NlRoute *s = &ri->route;
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    for (int i = 0; i < 6; i++) nl_put16(out + 2 * i, (u32)(u16)s->gate_hdr[i]);
    for (int k = 0; k < 10; k++)
        for (int i = 0; i < 40; i++) nl_put16(out + 12 + 80 * k + 2 * i, (u32)(u16)s->gate_sec[k][i]);
    nl_RouteNet_write(&s->net, out + 812);
    nl_put16(out + ri->count2_off, s->count2);
    for (int i = 0; i < 4; i++) nl_RoutePathHdr_write(&s->path[i].hdr, out + ri->path_off[i]);
    nl_arrs_write(r, out);
    if (final)
        for (u32 k = 0; k < s->net.sections; k++)
            nl_put32(out + 828 + 16 * k + 12, nl_ptr_word(r, s->sec_points[k], 1));
    return r->size;
}
static void route_release(NlRes *r)
{
    RouteInternal *ri = (RouteInternal *)r->data;
    if (!ri) return;
    free(ri->route.sec_points);
    free(ri);
    r->data = NULL;
}
const NlFmtOps nl_ops_route = { NL_FMT_ROUTE, "route", route_load, route_serialize, route_release };
const NlRoute *nl_res_route(const NlRes *r) { return r->ops == &nl_ops_route ? &((const RouteInternal *)r->data)->route : NULL; }

/* ==== MusyX sample directory (id 8) ================================================================== */
static int sdir_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlSdir *s = (NlSdir *)nl_alloc(sizeof *s);
    u32 n = 0;
    r->data = s;
    nl_blob_start(r, f, size);
    while ((u64)(n + 1) * NL_SDIRENT_SIZE <= size && nl_be16(f + (size_t)n * NL_SDIRENT_SIZE) != 0xFFFF)
        n++;
    s->nent = (int)n;
    s->ent = (NlSdirEnt *)typed(r, f, "sdir", 0, n, NL_SDIRENT_SIZE, sizeof(NlSdirEnt), nl_SdirEnt_read, nl_SdirEnt_write, err);
    NEED(!*err, "sdir: entries");
    return 0;
}
static size_t sdir_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    (void)final;   /* the reference counts and cartridge addresses are state the audio engine writes: see nl_audio_push_group */
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    nl_arrs_write(r, out);
    return r->size;
}
const NlFmtOps nl_ops_sdir = { NL_FMT_MUSYX_POOL, "sdir", sdir_load, sdir_serialize, generic_release };
const NlSdir *nl_res_sdir(const NlRes *r) { return r->ops == &nl_ops_sdir ? (const NlSdir *)r->data : NULL; }

/* ==== MusyX project (id 6) =========================================================================== */
static int proj_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlProj *s = (NlProj *)nl_alloc(sizeof *s);
    u32 p = 0;
    int n = 0;
    r->data = s;
    nl_blob_start(r, f, size);
    s->grp = (NlProjGroup *)nl_alloc(sizeof(NlProjGroup) * 64);
    while (p + 8 <= size && n < 64) {
        NlProjGroup *g = &s->grp[n];
        nl_ProjGroupHdr_read(&g->hdr, f + p);
        if (g->hdr.length < 8 || (u64)p + g->hdr.length > size || g->hdr.type > 1)
            break;
        g->file_off = p;
        g->noff = g->hdr.type == 0 ? 8 : 6;
        NEED(8 + 4 * g->noff <= (int)g->hdr.length, "proj: group shorter than its offsets");
        for (int i = 0; i < g->noff; i++) g->off[i] = nl_be32(f + p + 8 + 4 * i);
        nl_typed_mark(r, p, 8 + 4 * g->noff);
        if (g->hdr.type == 1) {
            u32 so = p + 8 + g->off[5];
            NEED(so >= p && (u64)so + 4 <= (u64)p + g->hdr.length, "proj: SFX table outside its group");
            g->nsfx = nl_be16(f + so);
            g->sfx_z = nl_be16(f + so + 2);
            NEED((u64)so + 4 + (u64)g->nsfx * NL_PROJSFX_SIZE <= (u64)p + g->hdr.length, "proj: SFX table runs past its group");
            nl_typed_mark(r, so, 4);
            g->sfx = (NlProjSfx *)typed(r, f, "proj sfx", so + 4, (u32)g->nsfx, NL_PROJSFX_SIZE, sizeof(NlProjSfx), nl_ProjSfx_read, nl_ProjSfx_write, err);
            NEED(!*err, "proj: SFX table");
        }
        p += g->hdr.length;
        n++;
    }
    s->ngrp = n;
    NEED(n > 0, "proj: no groups");
    return 0;
}
static size_t proj_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const NlProj *s = FMT_DATA(NlProj, r);
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    for (int k = 0; k < s->ngrp; k++) {
        const NlProjGroup *g = &s->grp[k];
        nl_ProjGroupHdr_write(&g->hdr, out + g->file_off);
        for (int i = 0; i < g->noff; i++) nl_put32(out + g->file_off + 8 + 4 * i, g->off[i]);
        if (g->hdr.type == 1) {
            nl_put16(out + g->file_off + 8 + g->off[5], (u32)g->nsfx);
            nl_put16(out + g->file_off + 8 + g->off[5] + 2, g->sfx_z);
        }
    }
    nl_arrs_write(r, out);
    if (final)   /* audio_init: byte 9 of every SFX entry goes from 0 to 0x1F */
        for (int k = 0; k < s->ngrp; k++) {
            const NlProjGroup *g = &s->grp[k];
            for (int i = 0; i < g->nsfx; i++)
                out[g->file_off + 8 + g->off[5] + 4 + (size_t)i * NL_PROJSFX_SIZE + 9] = 0x1F;
        }
    return r->size;
}
static void proj_release(NlRes *r)
{
    NlProj *s = (NlProj *)r->data;
    if (!s) return;
    free(s->grp);
    free(s);
    r->data = NULL;
}
const NlFmtOps nl_ops_proj = { NL_FMT_MUSYX_POOL, "proj", proj_load, proj_serialize, proj_release };
const NlProj *nl_res_proj(const NlRes *r) { return r->ops == &nl_ops_proj ? (const NlProj *)r->data : NULL; }

int nl_audio_push_group(NlRes *sdir_r, const NlRes *proj_r, u16 group_id, u32 base)
{
    NlSdir *sd;
    const NlProj *pj;
    if (!sdir_r || sdir_r->ops != &nl_ops_sdir || !proj_r || proj_r->ops != &nl_ops_proj)
        return 0;
    sd = (NlSdir *)sdir_r->data;
    pj = (const NlProj *)proj_r->data;
    for (int k = 0; k < pj->ngrp; k++) {
        const NlProjGroup *g = &pj->grp[k];
        u32 p;
        if (g->hdr.id != group_id)
            continue;
        if (!sd->registered) {
            for (int i = 0; i < sd->nent; i++) sd->ent[i].refcount = 0;
            sd->registered = 1;
        }
        /* the sample id list: u16s ended by 0xFFFF, at the group's second offset (bytes the project keeps verbatim) */
        for (p = g->file_off + 8 + g->off[1]; p + 2 <= proj_r->size; p += 2) {
            u16 id = nl_be16(proj_r->blob + p);
            if (id == 0xFFFF)
                break;
            for (int i = 0; i < sd->nent; i++)
                if (sd->ent[i].id == id) {
                    if (sd->ent[i].refcount == 0)
                        sd->ent[i].cart_addr = base + sd->ent[i].sample_off;
                    sd->ent[i].refcount++;
                    break;
                }
        }
        return 1;
    }
    return 0;
}

/* ==== MusyX macro pool (id 7) ======================================================================== */
static int pool_objs(NlRes *r, NlPool *s, const u8 *f, u32 p, u32 end, int *n, const char **err)
{
    while (p + 8 <= end) {
        NlPoolObj *o;
        u32 sz = nl_be32(f + p);
        if (sz < 8 || (u64)p + sz > end || *n >= 512)
            break;
        o = &s->obj[(*n)++];
        nl_PoolObjHdr_read(&o->hdr, f + p);
        nl_typed_mark(r, p, 8);
        o->ncmd = (int)((sz - 8) / 8);
        o->cmd = (NlMacroCmd *)typed(r, f, "pool macro", p + 8, (u32)o->ncmd, 8, sizeof(NlMacroCmd), nl_MacroCmd_read, nl_MacroCmd_write, err);
        if (*err) return -1;
        p += sz;
    }
    return 0;
}
static int pool_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlPool *s = (NlPool *)nl_alloc(sizeof *s);
    int n = 0;
    r->data = s;
    nl_blob_start(r, f, size);
    NEED(size >= 16, "pool: shorter than its header");
    for (int i = 0; i < 4; i++) s->off[i] = nl_be32(f + 4 * i);
    nl_typed_mark(r, 0, 16);
    NEED(s->off[0] <= s->off[1] && s->off[1] <= s->off[2] && s->off[2] <= size, "pool: list offsets out of order");
    s->obj = (NlPoolObj *)nl_alloc(sizeof(NlPoolObj) * 512);
    NEED(pool_objs(r, s, f, s->off[0], s->off[1], &n, err) == 0, "pool: macro");
    s->nmacro = n;
    NEED(pool_objs(r, s, f, s->off[1], s->off[2], &n, err) == 0, "pool: table");
    s->nobj = n;
    return 0;
}
static size_t pool_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const NlPool *s = FMT_DATA(NlPool, r);
    (void)final;
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    for (int i = 0; i < 4; i++) nl_put32(out + 4 * i, s->off[i]);
    /* object headers: each object starts where the previous one ended */
    for (int k = 0, p = 0; k < s->nobj; k++) {
        const NlPoolObj *o = &s->obj[k];
        if (k == 0) p = (int)s->off[0];
        else if (k == s->nmacro) p = (int)s->off[1];
        nl_PoolObjHdr_write(&o->hdr, out + p);
        p += (int)o->hdr.size;
    }
    nl_arrs_write(r, out);
    return r->size;
}
static void pool_release(NlRes *r)
{
    NlPool *s = (NlPool *)r->data;
    if (!s) return;
    free(s->obj);
    free(s);
    r->data = NULL;
}
const NlFmtOps nl_ops_pool = { NL_FMT_MUSYX_POOL, "pool", pool_load, pool_serialize, pool_release };
const NlPool *nl_res_pool(const NlRes *r) { return r->ops == &nl_ops_pool ? (const NlPool *)r->data : NULL; }

/* ==== songs ========================================================================================== */
static int song_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlSong *s = (NlSong *)nl_alloc(sizeof *s);
    u32 ti, ri_, cm, regs0, nreg;
    u32 toff[64];
    r->data = s;
    nl_blob_start(r, f, size);
    NEED(size >= NL_SONGHDR_SIZE, "song: shorter than its header");
    nl_SongHdr_read(&s->hdr, f);
    nl_typed_mark(r, 0, NL_SONGHDR_SIZE);
    ti = s->hdr.track_idx;
    ri_ = s->hdr.region_idx;
    cm = s->hdr.chan_map;
    NEED((u64)ti + 256 <= size && ri_ + 4 <= size && (u64)cm + 64 <= size, "song: index outside the file");
    for (int i = 0; i < 64; i++) toff[i] = nl_be32(f + ti + 4 * i);
    /* tracks: segments up to and including the region -2 terminator */
    for (int i = 0; i < 64; i++) {
        u32 p = toff[i];
        u32 n = 0;
        if (!p) continue;
        NEED((u64)p + 12 <= size, "song: track outside the file");
        for (;;) {
            NEED((u64)p + 12 * (n + 1) <= size, "song: track runs past the end");
            n++;
            if ((s16)nl_be16(f + p + 12 * (n - 1) + 8) < 0) break;   /* region -2, or -1 in songs 10 and 11 */
            NEED(n < 100000, "song: unterminated track");
        }
        s->track[i].nseg = (int)n;
        s->track[i].seg = (NlSongSeg *)typed(r, f, "song track", p, n, NL_SONGSEG_SIZE, sizeof(NlSongSeg), nl_SongSeg_read, nl_SongSeg_write, err);
        NEED(!*err, "song: track");
    }
    /* regions: the index lists their offsets; the first region starts right after it */
    regs0 = nl_be32(f + ri_);
    NEED(regs0 > ri_ && ((regs0 - ri_) & 3) == 0 && (regs0 - ri_) / 4 <= 512, "song: region index");
    nreg = (regs0 - ri_) / 4;
    s->nregion = nreg;
    for (u32 i = 0; i < nreg; i++) {
        u32 ro = nl_be32(f + ri_ + 4 * i);
        int dup = 0;
        NEED((u64)ro + NL_SONGREGIONHDR_SIZE <= size, "song: region outside the file");
        for (u32 j = 0; j < i; j++) if (nl_be32(f + ri_ + 4 * j) == ro) dup = 1;
        if (dup) continue;
        (void)typed(r, f, "song region", ro, 1, NL_SONGREGIONHDR_SIZE, sizeof(NlSongRegionHdr), nl_SongRegionHdr_read, nl_SongRegionHdr_write, err);
        NEED(!*err, "song: region header");
    }
    s->track_slot = nl_parr_add(r, f, "song track slots", ti, 64, 1, 0);
    s->region = (NlSongRegionHdr **)nl_parr_add(r, f, "song region index", ri_, nreg, 0, 0);
    for (int i = 0; i < 64; i++) if (s->track[i].seg) { /* the typed track is what the slot points at */ }
    s->chan_map = r->blob + cm;
    return 0;
}
static size_t song_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    const NlSong *s = FMT_DATA(NlSong, r);
    (void)final;
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    nl_SongHdr_write(&s->hdr, out);
    nl_arrs_write(r, out);
    nl_parrs_write(r, out, 0);
    return r->size;
}
const NlFmtOps nl_ops_song = { NL_FMT_SONG, "song", song_load, song_serialize, generic_release };
const NlSong *nl_res_song(const NlRes *r) { return r->ops == &nl_ops_song ? (const NlSong *)r->data : NULL; }

/* ==== samples (id 9) ================================================================================= */
static int samples_load(NlRes *r, const u8 *f, size_t size, const char **err)
{
    NlSamples *s = (NlSamples *)nl_alloc(sizeof *s);
    (void)err;
    r->data = s;
    nl_blob_start(r, f, size);
    s->size = (u32)size;
    s->bytes = r->blob;
    return 0;
}
static size_t samples_serialize(const NlRes *r, u8 *out, size_t cap, int final)
{
    (void)final;
    if (cap < r->size) return 0;
    memcpy(out, r->blob, r->size);
    return r->size;
}
const NlFmtOps nl_ops_samples = { NL_FMT_SAMPLES, "samples", samples_load, samples_serialize, generic_release };
const NlSamples *nl_res_samples(const NlRes *r) { return r->ops == &nl_ops_samples ? (const NlSamples *)r->data : NULL; }
