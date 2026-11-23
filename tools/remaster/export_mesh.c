/* tools/remaster/export_mesh.c - export one scene-node model of a race dump in
 * MODEL space, plus its exact placement, for tools/remaster/export_mesh.py.
 *
 *   export_mesh DUMP --list                      every scene node: index, model, pos, LOD0 triangles
 *   export_mesh DUMP --node N [--lod L] --out DIR
 *
 * The model's display list is interpreted by the production RSP interpreter
 * (game/render) standalone: a synthetic list loads an identity modelview and a
 * non-culling projection, then G_DLs the model stream. Face culling is removed
 * by clearing the cull bits of the stream's G_GEOMETRYMODE commands on a private
 * copy of RDRAM, so every triangle the model contains is exported (the game
 * back-face culls per view). Vertex positions come out as the s16 model-space
 * values the display list loads (1/16 ft); the placement (node +0x08: 3x3
 * rotation by rows at +0x00, position in ft at +0x24) is written to meta.json
 * and applied in double precision by the Python side:
 *     world_ft = R * (v / 16) + pos          (checked against a drawn call's MV)
 * Nothing here is written back to the game; the dump is only read.
 *
 * DIR/meta.json    node, model record, placement, draws, textures
 * DIR/verts.bin    per triangle vertex, draws in order: f32 x,y,z (model), f32 u,v
 *                  (normalized texture space, tile shift/uls and the bilinear
 *                  half-texel applied, as in rdl_dump --export-glb), u8 rgba
 * DIR/tex/N.png    decoded textures
 *
 * Build (from the repo root, after `make -C game/render BUILD=$B`):
 *   cc -std=c11 -O2 -Igame/render -o $B/export_mesh tools/remaster/export_mesh.c \
 *      tools/track/mirror/track_render.c tools/track/mirror/track_mem.c $B/librender.a -lz -lm
 * ROM: none (host tool; reads a dump the caller supplies)
 */
#include "rdl.h"
#include "../track/mirror/track_render.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <zlib.h>

static uint32_t rd32(const uint8_t *r, uint32_t a)
{
    a &= 0x7FFFFF;
    return ((uint32_t)r[a] << 24) | (r[a + 1] << 16) | (r[a + 2] << 8) | r[a + 3];
}
static uint16_t rd16(const uint8_t *r, uint32_t a) { a &= 0x7FFFFF; return (uint16_t)((r[a] << 8) | r[a + 1]); }
static void wr32(uint8_t *r, uint32_t a, uint32_t v)
{
    a &= 0x7FFFFF;
    r[a] = v >> 24; r[a + 1] = v >> 16; r[a + 2] = v >> 8; r[a + 3] = v;
}
static float rdf(const uint8_t *r, uint32_t a) { uint32_t u = rd32(r, a); float f; memcpy(&f, &u, 4); return f; }

static uint8_t *load_dump(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) { perror(path); return NULL; }
    uint8_t *d = calloc(1, 0x800000);
    int n = gzread(f, d, 0x800000);
    gzclose(f);
    if (n < 0x400000) { fprintf(stderr, "%s: short dump\n", path); free(d); return NULL; }
    uint32_t be = ((uint32_t)d[0] << 24) | (d[1] << 16) | (d[2] << 8) | d[3];
    if ((be & 0xFFFFFF00u) != 0x3C1A8000u) {
        for (size_t i = 0; i + 4 <= 0x800000; i += 4) {
            uint8_t a = d[i], b = d[i + 1];
            d[i] = d[i + 3]; d[i + 1] = d[i + 2]; d[i + 2] = b; d[i + 3] = a;
        }
    }
    return d;
}

/* ---- PNG (zlib) ---- */
typedef struct { uint8_t *p; size_t n, cap; } Buf;
static void bput(Buf *b, const void *d, size_t n)
{
    if (b->n + n > b->cap) { b->cap = (b->n + n) * 2 + 4096; b->p = realloc(b->p, b->cap); }
    memcpy(b->p + b->n, d, n); b->n += n;
}
static void p32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(Buf *f, const char *t, const uint8_t *d, uint32_t n)
{
    uint8_t h[8]; p32(h, n); memcpy(h + 4, t, 4); bput(f, h, 8);
    if (n) bput(f, d, n);
    uLong crc = crc32(0, (const Bytef *)t, 4);
    if (n) crc = crc32(crc, d, n);
    uint8_t c[4]; p32(c, (uint32_t)crc); bput(f, c, 4);
}
static int write_png(const char *path, const uint8_t *rgba, uint32_t w, uint32_t h)
{
    Buf f = { 0 };
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
    bput(&f, sig, 8);
    uint8_t ih[13]; p32(ih, w); p32(ih + 4, h); ih[8] = 8; ih[9] = 6; ih[10] = ih[11] = ih[12] = 0;
    chunk(&f, "IHDR", ih, 13);
    size_t rn = (size_t)(w * 4 + 1) * h;
    uint8_t *raw = malloc(rn);
    for (uint32_t y = 0; y < h; y++) { raw[y * (w * 4 + 1)] = 0; memcpy(raw + y * (w * 4 + 1) + 1, rgba + (size_t)y * w * 4, w * 4); }
    uLongf zn = compressBound(rn); uint8_t *z = malloc(zn);
    compress2(z, &zn, raw, rn, 6);
    chunk(&f, "IDAT", z, (uint32_t)zn); chunk(&f, "IEND", NULL, 0);
    FILE *o = fopen(path, "wb");
    if (!o) return -1;
    fwrite(f.p, 1, f.n, o); fclose(o);
    free(raw); free(z); free(f.p);
    return 0;
}

/* ---- scene nodes ---- */
typedef struct {
    int idx;
    uint32_t node, model, stream[8];
    int nlod;
    char name[17];
    float rot[9], pos[3];
    uint32_t flags;
    uint32_t place;
} Node;

static int get_node(const uint8_t *r, int i, Node *n)
{
    n->idx = i;
    n->node = TRK_NODES + (uint32_t)i * TRK_NODE_STRIDE;
    int zero = 1;
    for (uint32_t k = 0; k < TRK_NODE_STRIDE; k += 4) if (rd32(r, n->node + k)) { zero = 0; break; }
    if (zero) return -1;
    n->flags = rd32(r, n->node);
    uint16_t id = rd16(r, n->node + 0x14);
    uint32_t tab = rd32(r, TRK_MODEL_TABS + (uint32_t)(id >> 10) * 8);
    n->model = 0; n->nlod = 0; n->name[0] = 0; n->place = 0;
    memset(n->rot, 0, sizeof n->rot); memset(n->pos, 0, sizeof n->pos);
    if ((tab >> 24) != 0x80) return 0;
    n->model = tab + (uint32_t)(id & 0x3FF) * 0x58;
    int16_t nl = (int16_t)rd16(r, n->model + 0x16);
    if (nl <= 0 || nl > 8) return 0;
    n->nlod = nl;
    for (int l = 0; l < nl; l++) n->stream[l] = rd32(r, n->model + 0x20 + 16u * l);
    for (int k = 0; k < 16; k++) { char c = (char)r[(n->model + k) & 0x7FFFFF]; n->name[k] = c; if (!c) break; }
    n->name[16] = 0;
    n->place = rd32(r, n->node + 8);
    if ((n->place >> 24) == 0x80) {
        for (int k = 0; k < 9; k++) n->rot[k] = rdf(r, n->place + 4u * k);
        for (int k = 0; k < 3; k++) n->pos[k] = rdf(r, n->place + 0x24 + 4u * k);
    }
    return 1;
}

/* Clear the cull bits of every G_GEOMETRYMODE in the stream (recursing G_DL). */
static void patch_stream(uint8_t *r, uint32_t s, int depth, uint32_t *seen, int *nseen)
{
    if (depth > 8 || (s >> 24) != 0x80) return;
    for (int i = 0; i < *nseen; i++) if (seen[i] == s) return;
    if (*nseen < 512) seen[(*nseen)++] = s;
    for (uint32_t a = s; a < s + 0x40000; a += 8) {
        uint8_t op = r[a & 0x7FFFFF];
        if (op == 0xDF) return;
        if (op == 0xD9) wr32(r, a + 4, rd32(r, a + 4) & ~0x600u);   /* G_CULL_FRONT|G_CULL_BACK */
        else if (op == 0xDE) {
            patch_stream(r, rd32(r, a + 4), depth + 1, seen, nseen);
            if (r[(a + 1) & 0x7FFFFF] == 1) return;   /* G_DL branch (no return) */
        }
    }
}

static void put_mtx(uint8_t *r, uint32_t a, const float m[4][4])
{
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {
        int32_t v = (int32_t)lrintf(m[i][j] * 65536.f);
        uint32_t ip = ((uint32_t)v >> 16) & 0xFFFF, fp = (uint32_t)v & 0xFFFF;
        uint32_t k = (uint32_t)(i * 4 + j);
        r[(a + k * 2) & 0x7FFFFF] = ip >> 8; r[(a + k * 2 + 1) & 0x7FFFFF] = ip;
        r[(a + 32 + k * 2) & 0x7FFFFF] = fp >> 8; r[(a + 32 + k * 2 + 1) & 0x7FFFFF] = fp;
    }
}

static float shiftf(int sh) { return sh == 0 ? 1.f : sh <= 10 ? 1.f / (float)(1 << sh) : (float)(1 << (16 - sh)); }

static int run_node(uint8_t *r, const Node *n, int lod, int decode, RdlFrame *fr)
{
    uint32_t stream = n->stream[lod];
    /* scratch: a zero 512-byte run at the top of RDRAM (checked) for the synthetic list */
    uint32_t sc = 0x7FFC00;
    for (uint32_t k = 0; k < 0x200; k++) if (r[sc + k]) { fprintf(stderr, "scratch not free\n"); return -1; }
    uint32_t seen[512]; int ns = 0;
    patch_stream(r, stream, 0, seen, &ns);
    float id[4][4] = { {1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,1} };
    float pr[4][4] = { {1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,30000.f} };
    put_mtx(r, sc + 0x100, id);
    put_mtx(r, sc + 0x180, pr);
    uint32_t va = 0x80000000u | sc;
    wr32(r, sc + 0x00, 0xDA380003); wr32(r, sc + 0x04, va + 0x100);   /* G_MTX modelview LOAD */
    wr32(r, sc + 0x08, 0xDA380007); wr32(r, sc + 0x0C, va + 0x180);   /* G_MTX projection LOAD */
    wr32(r, sc + 0x10, 0xDE000000); wr32(r, sc + 0x14, stream);       /* G_DL model */
    wr32(r, sc + 0x18, 0xDF000000); wr32(r, sc + 0x1C, 0);
    RdlMemory *mem = rdl_mem_from_image(r, 0x800000);
    RdlParams p = { mem, va, 0, decode, 0, NULL, 1, 0, NULL, 0, 0, 0, 0, 0 };
    int rc = rdl_run_frame(&p, fr);
    rdl_mem_free(mem);
    return rc;
}

static int main_list(uint8_t *orig)
{
    printf("idx  flags    model     name              nlod  tris0  pos(ft)\n");
    uint8_t *r = malloc(0x800000);
    for (int i = 0; i < 2048; i++) {
        Node n;
        int g = get_node(orig, i, &n);
        if (g < 0) break;
        if (g == 0) { printf("%4d %08X (no model)\n", i, n.flags); continue; }
        memcpy(r, orig, 0x800000);
        RdlFrame fr; memset(&fr, 0, sizeof fr);
        int tris = -1;
        if ((n.stream[0] >> 24) == 0x80 && run_node(r, &n, 0, 0, &fr) >= 0) {
            tris = 0;
            for (uint32_t d = 0; d < fr.ndraws; d++) if (fr.draws[d].kind == RDL_KIND_TRIS) tris += (int)fr.draws[d].nverts / 3;
            rdl_frame_free(&fr);
        }
        printf("%4d %08X %08X  %-16s  %d  %6d  %.1f %.1f %.1f\n", i, n.flags, n.model, n.name, n.nlod, tris, n.pos[0], n.pos[1], n.pos[2]);
    }
    free(r);
    return 0;
}

static void jnum(FILE *f, float v) { fprintf(f, "%.9g", (double)v); }

static int main_export(uint8_t *orig, int node, int lod, const char *out)
{
    Node n;
    if (get_node(orig, node, &n) <= 0 || lod >= n.nlod) { fprintf(stderr, "node %d has no model / LOD %d\n", node, lod); return 1; }
    uint8_t *r = malloc(0x800000);
    memcpy(r, orig, 0x800000);
    RdlFrame fr; memset(&fr, 0, sizeof fr);
    if (run_node(r, &n, lod, 1, &fr) < 0) { fprintf(stderr, "interpreter failed\n"); return 1; }
    char p[1024];
    snprintf(p, sizeof p, "%s", out); mkdir(p, 0755);
    snprintf(p, sizeof p, "%s/tex", out); mkdir(p, 0755);
    for (uint32_t i = 0; i < fr.ntextures; i++) {
        snprintf(p, sizeof p, "%s/tex/%u.png", out, i);
        if (fr.textures[i].ok) write_png(p, fr.textures[i].rgba, fr.textures[i].w, fr.textures[i].h);
    }
    snprintf(p, sizeof p, "%s/verts.bin", out);
    FILE *vb = fopen(p, "wb");
    snprintf(p, sizeof p, "%s/meta.json", out);
    FILE *f = fopen(p, "w");
    fprintf(f, "{\n \"node\": %d, \"node_addr\": \"%08X\", \"model_record\": \"%08X\", \"name\": \"%s\", \"lod\": %d, \"stream\": \"%08X\",\n",
            n.idx, n.node, n.model, n.name, lod, n.stream[lod]);
    fprintf(f, " \"placement_addr\": \"%08X\", \"flags\": \"%08X\", \"rot\": [", n.place, n.flags);
    for (int k = 0; k < 9; k++) { if (k) fprintf(f, ", "); jnum(f, n.rot[k]); }
    fprintf(f, "], \"pos\": [");
    for (int k = 0; k < 3; k++) { if (k) fprintf(f, ", "); jnum(f, n.pos[k]); }
    fprintf(f, "],\n \"textures\": [\n");
    for (uint32_t i = 0; i < fr.ntextures; i++) {
        const RdlTexture *t = &fr.textures[i];
        fprintf(f, "  {\"file\": \"tex/%u.png\", \"key\": \"%016llX\", \"w\": %u, \"h\": %u, \"mode_s\": %u, \"mode_t\": %u, \"ok\": %u, \"src\": \"%08X\", \"fmt\": %u, \"siz\": %u}%s\n",
                i, (unsigned long long)t->key, t->w, t->h, t->mode_s, t->mode_t, t->ok, t->src, t->fmt, t->siz, i + 1 < fr.ntextures ? "," : "");
    }
    fprintf(f, " ],\n \"draws\": [\n");
    uint32_t nv = 0, first = 1;
    for (uint32_t k = 0; k < fr.ndraws; k++) {
        const RdlDraw *d = &fr.draws[k];
        if (d->kind != RDL_KIND_TRIS || !d->nverts) continue;
        int t = d->tex[0];
        const RdlTexture *tx = (t >= 0 && fr.textures[t].ok) ? &fr.textures[t] : NULL;
        int lin = ((d->om_h >> 12) & 3) == 2 && ((d->om_h >> 20) & 3) != 2;
        float sh_s = shiftf(d->tile[0].shifts), sh_t = shiftf(d->tile[0].shiftt);
        float uls = d->tile[0].uls / 4.f, ult = d->tile[0].ult / 4.f;
        char cs[200], bs[128];
        rdl_combiner_str(d->comb_w0, d->comb_w1, cs, sizeof cs);
        rdl_blender_str(d->om_l, bs, sizeof bs);
        fprintf(f, "%s  {\"first\": %u, \"n\": %u, \"tex\": %d, \"geom\": \"%08X\", \"lighting\": %d, \"comb\": \"%s\", \"blend\": \"%s\", \"dl\": \"%08X\"}",
                first ? "" : ",\n", nv, d->nverts, tx ? t : -1, d->geom, (d->geom & 0x20000) ? 1 : 0, cs, bs, d->dl_addr);
        first = 0;
        for (uint32_t v = 0; v < d->nverts; v++) {
            uint32_t vi = d->first_vertex + v;
            const RdlVertex *vx = &fr.verts[vi];
            float rec[5] = { fr.vmodel[vi][0], fr.vmodel[vi][1], fr.vmodel[vi][2], 0, 0 };
            if (tx) {
                rec[3] = (vx->st[0] * sh_s - uls + (lin ? 0.5f : 0.f)) / (float)tx->w;
                rec[4] = (vx->st[1] * sh_t - ult + (lin ? 0.5f : 0.f)) / (float)tx->h;
            }
            fwrite(rec, 4, 5, vb);
            fwrite(vx->rgba, 1, 4, vb);
        }
        nv += d->nverts;
    }
    fprintf(f, "\n ],\n \"nverts\": %u, \"unknown_ops\": %u, \"errors\": %u\n}\n", nv, fr.stats.unknown_ops, fr.stats.errors);
    fclose(f); fclose(vb);
    printf("node %d %s LOD%d: %u tri-verts (%u tris), %u textures -> %s\n", n.idx, n.name, lod, nv, nv / 3, fr.ntextures, out);
    rdl_frame_free(&fr);
    free(r);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: export_mesh DUMP --list | --node N [--lod L] --out DIR\n"); return 2; }
    uint8_t *r = load_dump(argv[1]);
    if (!r) return 1;
    int node = -1, lod = 0, list = 0;
    const char *out = NULL;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--list")) list = 1;
        else if (!strcmp(argv[i], "--node") && i + 1 < argc) node = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--lod") && i + 1 < argc) lod = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
    }
    if (list) return main_list(r);
    if (node < 0 || !out) { fprintf(stderr, "need --node N --out DIR\n"); return 2; }
    return main_export(r, node, lod, out);
}
