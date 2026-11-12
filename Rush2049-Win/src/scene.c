/* Rush2049-Win/src/scene.c — STAND-IN scene (port of SceneAssets.swift and
 * the stand-in branch of Renderer.swift, docs/061 sec. 5).
 *
 * Everything comes from the single resources folder: meshes/<name>_mesh.json
 * + meshes/<name>_textures.json (texture table keyed by docs/062 key: w, h,
 * cms, cmt), pixels from textures/<KEY>.png (any resolution: UVs stay in the
 * original texel space). Texture wrap per group from cms/cmt (0 wrap,
 * 1 mirror, 2 clamp). Not the game's draw code. */
#include "scene.h"
#include "gl.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float px, py, pz, nx, ny, nz, u, v, r, g, b, a; } SV;   /* Vertex (Renderer.swift) */
typedef struct { GLuint tex; GLuint sampler; int start, count; } Group;
typedef struct { SV *local; int nv; Group *groups; int ng; int loaded; } Mesh;

static GLuint g_prog, g_white;
static GLint g_u_vp;
static GLuint g_samplers[9];

static Mesh g_venue;
static char g_venue_name[64];
static GLuint g_venue_vao, g_venue_vbo;
static Mesh g_cars[16];
static GLuint g_car_vao[8], g_car_vbo[8];
static int g_car_vbo_body[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static SV *g_car_tmp;
static int g_car_tmp_n;
static float g_mesh_time;

/* ---- texture cache (key -> GL texture) ---- */
typedef struct { char key[20]; GLuint tex; } TexEnt;
static TexEnt *g_tex;
static int g_ntex, g_captex;

static GLuint texture_for(const char *key)
{
    for (int i = 0; i < g_ntex; i++) if (!strcmp(g_tex[i].key, key)) return g_tex[i].tex;
    char name[40];
    snprintf(name, sizeof name, "%s.png", key);
    const char *p = res_file("textures", name);
    int w, h;
    unsigned char *px = p ? png_load(p, &w, &h) : NULL;
    if (!px) return 0;
    GLuint t = gl_texture_rgba(w, h, px);
    free(px);
    if (g_ntex == g_captex) { g_captex = g_captex ? g_captex * 2 : 256; g_tex = (TexEnt *)realloc(g_tex, (size_t)g_captex * sizeof *g_tex); }
    snprintf(g_tex[g_ntex].key, sizeof g_tex[0].key, "%s", key);
    g_tex[g_ntex++].tex = t;
    return t;
}

static GLuint sampler_for(int cms, int cmt)
{
    if (cms < 0 || cms > 2) cms = 0;
    if (cmt < 0 || cmt > 2) cmt = 0;
    return g_samplers[cms * 3 + cmt];
}

static const char *VS =
    "#version 330 core\n"
    "layout(location=0) in vec3 pos; layout(location=1) in vec3 nrm; layout(location=2) in vec2 uv; layout(location=3) in vec4 col;\n"
    "uniform mat4 vp; out vec2 vuv; out vec4 vcol;\n"
    "void main(){ gl_Position = vp * vec4(pos, 1.0); vuv = uv; vcol = col; }\n";
/* N64 combiner stand-in: texture x vertex colour (lighting baked in vertex colours) */
static const char *FS =
    "#version 330 core\n"
    "in vec2 vuv; in vec4 vcol; uniform sampler2D tex; out vec4 o;\n"
    "void main(){ vec4 t = texture(tex, vuv); o = vec4(t.rgb * vcol.rgb, t.a * vcol.a); }\n";

int scene_init(void)
{
    g_prog = gl_program("scene", VS, FS);
    if (!g_prog) return -1;
    g_u_vp = glGetUniformLocation(g_prog, "vp");
    static const unsigned char white[4] = { 255, 255, 255, 255 };
    g_white = gl_texture_rgba(1, 1, white);
    glGenSamplers(9, g_samplers);
    for (int s = 0; s < 3; s++)
        for (int t = 0; t < 3; t++) {
            GLuint sm = g_samplers[s * 3 + t];
            GLint ms = s == 1 ? GL_MIRRORED_REPEAT : s == 2 ? GL_CLAMP_TO_EDGE : GL_REPEAT;
            GLint mt = t == 1 ? GL_MIRRORED_REPEAT : t == 2 ? GL_CLAMP_TO_EDGE : GL_REPEAT;
            glSamplerParameteri(sm, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glSamplerParameteri(sm, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glSamplerParameteri(sm, GL_TEXTURE_WRAP_S, ms);
            glSamplerParameteri(sm, GL_TEXTURE_WRAP_T, mt);
        }
    return 0;
}

static void setup_vao(GLuint vao, GLuint vbo)
{
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SV), (void *)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(SV), (void *)(3 * sizeof(float)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(SV), (void *)(6 * sizeof(float)));
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(SV), (void *)(8 * sizeof(float)));
    for (int i = 0; i < 4; i++) glEnableVertexAttribArray((GLuint)i);
    glBindVertexArray(0);
}

/* texture table: key -> (key, w, h, cms, cmt) */
typedef struct { const char *name; const char *key; int w, h, cms, cmt; } TexInfo;

static Js *load_json(const char *name)
{
    char f[96];
    snprintf(f, sizeof f, "%s.json", name);
    const char *p = res_file("meshes", f);
    unsigned char *txt = p ? read_file(p, NULL) : NULL;
    if (!txt) return NULL;
    Js *j = json_parse((const char *)txt);
    free(txt);
    return j;
}

static const Js *manifest_entry(const Js *man, const char *key)
{
    const Js *e = json_get(man, key);
    return e && e->type == JS_OBJ && json_get(e, "w") && json_get(e, "h") ? e : NULL;
}

typedef enum { XF_VENUE, XF_CAR } Xf;

static V3 xform(Xf xf, float x, float y, float z)
{
    /* ROM venue frame (x east, y up, z south) -> app (x, z, y);
     * ROM car-local (1/16 ft): x body x, y up, z nose -> (nose, bodyX, up) */
    return xf == XF_VENUE ? v3(x, z, y) : v3(z / 16, x / 16, y / 16);
}

static int cmp_str(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }

/* build vertices grouped by texture key (sorted, as the Swift dictionary sort) */
static int build(const char *name, Xf xf, Mesh *out)
{
    char mn[96], tn[96];
    snprintf(mn, sizeof mn, "%s_mesh", name);
    snprintf(tn, sizeof tn, "%s_textures", name);
    double t0 = now_s();
    Js *mesh = load_json(mn);
    const Js *tris = mesh ? json_get(mesh, "triangles") : NULL;
    if (!tris || tris->type != JS_ARR) { fprintf(stderr, "[assets] %s.json missing/undecodable\n", mn); json_free(mesh); return -1; }
    Js *man = load_json(tn);
    if (!man) fprintf(stderr, "[assets] manifest %s.json not found - untextured\n", tn);
    /* distinct keys */
    int nt = tris->n;
    const char **keys = (const char **)malloc((size_t)(nt ? nt : 1) * sizeof *keys);
    int nk = 0;
    for (int i = 0; i < nt; i++) {
        const Js *tx = json_get(&tris->kids[i], "tex");
        keys[nk++] = tx && tx->type == JS_STR ? tx->str : "";
    }
    qsort(keys, (size_t)nk, sizeof *keys, cmp_str);
    int nu = 0;
    for (int i = 0; i < nk; i++) if (!nu || strcmp(keys[nu - 1], keys[i])) keys[nu++] = keys[i];
    out->local = (SV *)malloc((size_t)(nt ? nt : 1) * 3 * sizeof(SV));
    out->groups = (Group *)calloc((size_t)(nu ? nu : 1), sizeof(Group));
    out->nv = 0; out->ng = 0;
    int fails = 0;
    for (int g = 0; g < nu; g++) {
        const Js *info = man ? manifest_entry(man, keys[g]) : NULL;
        float tw = info ? (float)json_num(json_get(info, "w"), 1) : 1, th = info ? (float)json_num(json_get(info, "h"), 1) : 1;
        int start = out->nv;
        for (int i = 0; i < nt; i++) {
            const Js *t = &tris->kids[i];
            const Js *tx = json_get(t, "tex");
            if (strcmp(tx && tx->type == JS_STR ? tx->str : "", keys[g])) continue;
            const Js *P = json_get(t, "p"), *C = json_get(t, "c"), *U = json_get(t, "uv");
            if (!P || P->n < 3 || !C || C->n < 3 || !U || U->n < 3) continue;
            V3 p[3];
            for (int k = 0; k < 3; k++) {
                const Js *q = &P->kids[k];
                p[k] = xform(xf, (float)json_num(q->n > 0 ? &q->kids[0] : NULL, 0), (float)json_num(q->n > 1 ? &q->kids[1] : NULL, 0),
                             (float)json_num(q->n > 2 ? &q->kids[2] : NULL, 0));
            }
            V3 n = v3norm(v3cross(v3sub(p[1], p[0]), v3sub(p[2], p[0])));
            if (!(n.x == n.x) || !isfinite(n.x)) n = v3(0, 0, 1);
            for (int k = 0; k < 3; k++) {
                const Js *c = &C->kids[k], *u = &U->kids[k];
                SV *v = &out->local[out->nv++];
                v->px = p[k].x; v->py = p[k].y; v->pz = p[k].z;
                v->nx = n.x; v->ny = n.y; v->nz = n.z;
                v->u = (float)json_num(u->n > 0 ? &u->kids[0] : NULL, 0) / 32 / tw;
                v->v = (float)json_num(u->n > 1 ? &u->kids[1] : NULL, 0) / 32 / th;
                v->r = (float)json_num(c->n > 0 ? &c->kids[0] : NULL, 255) / 255;
                v->g = (float)json_num(c->n > 1 ? &c->kids[1] : NULL, 255) / 255;
                v->b = (float)json_num(c->n > 2 ? &c->kids[2] : NULL, 255) / 255;
                v->a = (float)json_num(c->n > 3 ? &c->kids[3] : NULL, 255) / 255;
            }
        }
        GLuint tex = 0;
        if (info) {
            const Js *k = json_get(info, "key");
            tex = texture_for(k && k->type == JS_STR ? k->str : keys[g]);
            if (!tex) fails++;
        }
        Group *gr = &out->groups[out->ng++];
        gr->tex = tex;
        gr->sampler = sampler_for(info ? (int)json_num(json_get(info, "cms"), 0) : 0, info ? (int)json_num(json_get(info, "cmt"), 0) : 0);
        gr->start = start;
        gr->count = out->nv - start;
    }
    fprintf(stderr, "[assets] %s %s: %d tris, %d texture groups, %d manifest entries, %d texture load failures (%.2f s)\n",
            xf == XF_VENUE ? "venue" : "car", name, nt, out->ng, man ? man->n : 0, fails, now_s() - t0);
    free(keys);
    json_free(man);
    json_free(mesh);
    out->loaded = 1;
    return 0;
}

int scene_load_venue(const char *name)
{
    if (!strcmp(name, g_venue_name) && g_venue.loaded) return 0;
    Mesh m;
    memset(&m, 0, sizeof m);
    if (build(name, XF_VENUE, &m) != 0) return -1;
    free(g_venue.local); free(g_venue.groups);
    g_venue = m;
    if (!g_venue_vao) { glGenVertexArrays(1, &g_venue_vao); glGenBuffers(1, &g_venue_vbo); setup_vao(g_venue_vao, g_venue_vbo); }
    glBindBuffer(GL_ARRAY_BUFFER, g_venue_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((m.nv ? m.nv : 1) * sizeof(SV)), m.local, GL_STATIC_DRAW);
    snprintf(g_venue_name, sizeof g_venue_name, "%s", name);
    return 0;
}

static Mesh *car_asset(int body)
{
    if (body < 0 || body >= 16) return NULL;
    Mesh *m = &g_cars[body];
    if (m->loaded) return m->nv ? m : NULL;
    char name[16];
    snprintf(name, sizeof name, "car_%02d", body);
    if (build(name, XF_CAR, m) != 0) { m->loaded = 1; m->nv = 0; return NULL; }
    return m->nv ? m : NULL;
}

static void draw_groups(GLuint vao, const Group *g, int n)
{
    glBindVertexArray(vao);
    for (int i = 0; i < n; i++) {
        if (!g[i].count) continue;
        glBindTexture(GL_TEXTURE_2D, g[i].tex ? g[i].tex : g_white);
        glBindSampler(0, g[i].sampler);
        glDrawArrays(GL_TRIANGLES, g[i].start, g[i].count);
    }
    glBindSampler(0, 0);
    glBindVertexArray(0);
}

static void draw_car(int slot, const CarPose *p)
{
    if (slot >= 8) return;
    Mesh *a = car_asset(p->body);
    if (!a) return;
    if (!g_car_vao[slot]) { glGenVertexArrays(1, &g_car_vao[slot]); glGenBuffers(1, &g_car_vbo[slot]); setup_vao(g_car_vao[slot], g_car_vbo[slot]); }
    if (g_car_tmp_n < a->nv) { g_car_tmp_n = a->nv; g_car_tmp = (SV *)realloc(g_car_tmp, (size_t)a->nv * sizeof(SV)); }
    for (int i = 0; i < a->nv; i++) {
        SV v = a->local[i];
        V3 q = v3add(p->pos, v3add(v3mul(p->fwd, v.px), v3add(v3mul(p->left, v.py), v3mul(p->up, v.pz))));
        V3 n = v3add(v3mul(p->fwd, v.nx), v3add(v3mul(p->left, v.ny), v3mul(p->up, v.nz)));
        v.px = q.x; v.py = q.y; v.pz = q.z; v.nx = n.x; v.ny = n.y; v.nz = n.z;
        g_car_tmp[i] = v;
    }
    glBindBuffer(GL_ARRAY_BUFFER, g_car_vbo[slot]);
    if (g_car_vbo_body[slot] != p->body) {
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(a->nv * sizeof(SV)), g_car_tmp, GL_DYNAMIC_DRAW);
        g_car_vbo_body[slot] = p->body;
    } else {
        glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(a->nv * sizeof(SV)), g_car_tmp);
    }
    draw_groups(g_car_vao[slot], a->groups, a->ng);
}

void scene_draw(const CarPose *poses, int n, int player, int orbit, float dt, int W, int H)
{
    if (!g_prog) return;
    /* host chase camera (the ROM camera is not ported) */
    V3 eye = v3(0, 0, 10), target = v3(0, 0, 0), up = v3(0, 0, 1);
    if (player >= 0 && player < n) {
        const CarPose *c = &poses[player];
        if (orbit) {
            g_mesh_time += dt;
            float a = g_mesh_time * 0.15f;
            eye = v3add(c->pos, v3(cosf(a) * 140, sinf(a) * 140, 90));
            target = c->pos;
        } else {
            const char *e = getenv("RUSH_CAMDIST");
            float cd = e && atof(e) > 0 ? (float)atof(e) : 24;   /* chase distance (ft) */
            eye = v3add(v3sub(c->pos, v3mul(c->fwd, cd)), v3(0, 0, cd * 10 / 24));
            target = v3add(v3add(c->pos, v3mul(c->fwd, 30)), v3(0, 0, 4));
        }
    }
    float view[16], proj[16], vp[16];
    m4_lookat(view, eye, target, up);
    m4_persp(proj, 70.0f, (float)W / (float)(H > 0 ? H : 1), 0.5f, 5000.0f);
    m4_mul(vp, proj, view);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glUseProgram(g_prog);
    glUniformMatrix4fv(g_u_vp, 1, GL_FALSE, vp);
    glActiveTexture(GL_TEXTURE0);
    if (g_venue.loaded) draw_groups(g_venue_vao, g_venue.groups, g_venue.ng);
    for (int i = 0; i < n; i++) draw_car(i, &poses[i]);
    glUseProgram(0);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
}
