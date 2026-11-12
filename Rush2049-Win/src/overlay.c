/* Rush2049-Win/src/overlay.c — port of UI/MenuOverlay.swift + UI/ROMFont.swift.
 *
 * ROM-authentic content: mode list from the string table (decompiled
 * front end), the car names from the game's data, yellow highlight (the ROM's
 * colour 0x16), the decompiled main-menu draw (0x803ADDA8) command list, the
 * ROM HUD callbacks' recorded text calls and the ROM minimap raster.
 *
 * The game's fonts are 4-bit intensity atlases, 96 texels wide, two banks per
 * font (big + small), with per-glyph box metrics. Text is drawn as the RDP
 * does: colour = PRIM, alpha = texel intensity.
 *
 * Coordinates here are top-left origin pixels (the Swift code used CoreGraphics
 * y-up; every position below is the same rectangle converted). */
#include "overlay.h"
#include "frontend.h"
#include "gl.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ------------------------------------------------------------- ROM font */

typedef struct { int bank, x0, y0, x1, y1, ok; } Glyph;
static Glyph g_big[128], g_small[128];
static int g_font_loaded;
static int g_bank_h[2][2];                 /* [small][bank] */
static GLuint g_bank_tex[2][2];
static unsigned char *g_bank_px[2][2];

static void load_metrics(const Js *o, Glyph *t)
{
    if (!o || o->type != JS_OBJ) return;
    for (int i = 0; i < o->n; i++) {
        int c = atoi(o->kids[i].key);
        if (c < 0 || c >= 128) continue;
        const Js *m = &o->kids[i];
        t[c].bank = (int)json_num(json_get(m, "bank"), 0);
        t[c].x0 = (int)json_num(json_get(m, "x0"), 0);
        t[c].y0 = (int)json_num(json_get(m, "y0"), 0);
        t[c].x1 = (int)json_num(json_get(m, "x1"), 0);
        t[c].y1 = (int)json_num(json_get(m, "y1"), 0);
        t[c].ok = 1;
    }
}

int romfont_load(void)
{
    static int tried;
    if (g_font_loaded || tried) return g_font_loaded ? 0 : -1;
    tried = 1;
    static const char *names[2][2] = { { "font_big0.png", "font_big1.png" }, { "font_small0.png", "font_small1.png" } };
    for (int s = 0; s < 2; s++)
        for (int b = 0; b < 2; b++) {
            const char *p = res_file("ui", names[s][b]);
            int w = 0, h = 0;
            g_bank_px[s][b] = p ? png_load_gray(p, &w, &h) : NULL;
            g_bank_h[s][b] = g_bank_px[s][b] && w == 96 ? h : 0;
        }
    const char *mp = res_file("ui", "font_metrics.json");
    unsigned char *txt = mp ? read_file(mp, NULL) : NULL;
    Js *j = txt ? json_parse((const char *)txt) : NULL;
    free(txt);
    if (j) { load_metrics(json_get(j, "big"), g_big); load_metrics(json_get(j, "small"), g_small); json_free(j); }
    int nb = 0, ns = 0;
    for (int i = 0; i < 128; i++) { nb += g_big[i].ok; ns += g_small[i].ok; }
    g_font_loaded = nb > 0;
    if (g_font_loaded) fprintf(stderr, "[font] ROM font loaded: big %d glyphs, small %d glyphs\n", nb, ns);
    return g_font_loaded ? 0 : -1;
}

static const Glyph *glyph(int c, int small)
{
    if (c < 0 || c >= 128) return NULL;
    const Glyph *g = small ? &g_small[c] : &g_big[c];
    return g->ok ? g : NULL;
}

float romfont_char_width(int c, int small)
{
    const Glyph *g = glyph(c, small);
    return g ? (float)(g->x1 - g->x0 + (small ? 1 : 2)) : (small ? 6.0f : 8.0f);
}

float romfont_width(const char *s, int small)
{
    float t = 0;
    for (; *s; s++) t += romfont_char_width((unsigned char)*s, small);
    return t;
}

static float glyph_height(int small)
{
    const Glyph *g = glyph('A', small);
    return g ? (float)(g->y1 - g->y0) : (small ? 12.0f : 15.0f);
}

/* ------------------------------------------------------------ 2D batch */

typedef struct { float x, y, u, v, r, g, b, a; } V2D;
#define BATCH_MAX 16384
static V2D g_v[BATCH_MAX];
static int g_nv;
static GLuint g_prog, g_vao, g_vbo, g_white, g_cur_tex, g_menu_bg;
static int g_menu_bg_w, g_menu_bg_h;
static GLint g_u_screen;

static const char *VS2D =
    "#version 330 core\n"
    "layout(location=0) in vec2 p; layout(location=1) in vec2 uv; layout(location=2) in vec4 c;\n"
    "uniform vec2 screen; out vec2 vuv; out vec4 vc;\n"
    "void main(){ vuv=uv; vc=c; gl_Position=vec4(p.x/screen.x*2.0-1.0, 1.0-p.y/screen.y*2.0, 0.0, 1.0); }\n";
static const char *FS2D =
    "#version 330 core\n"
    "in vec2 vuv; in vec4 vc; uniform sampler2D tex; out vec4 o;\n"
    "void main(){ o = texture(tex, vuv) * vc; }\n";

static void flush(void)
{
    if (!g_nv) return;
    glBindTexture(GL_TEXTURE_2D, g_cur_tex);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(g_nv * sizeof(V2D)), g_v, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, g_nv);
    g_nv = 0;
}

static void quad(GLuint tex, float x, float y, float w, float h, float u0, float v0, float u1, float v1,
                 float r, float g, float b, float a)
{
    if (tex != g_cur_tex) { flush(); g_cur_tex = tex; }
    if (g_nv + 6 > BATCH_MAX) flush();
    V2D q[4] = { { x, y, u0, v0, r, g, b, a }, { x + w, y, u1, v0, r, g, b, a },
                 { x + w, y + h, u1, v1, r, g, b, a }, { x, y + h, u0, v1, r, g, b, a } };
    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; i++) g_v[g_nv++] = q[idx[i]];
}

typedef struct { float r, g, b, a; } Col;
static Col col(float r, float g, float b, float a) { Col c = { r, g, b, a }; return c; }
static Col with_a(Col c, float a) { c.a = a; return c; }

static void fill(float x, float y, float w, float h, Col c) { quad(g_white, x, y, w, h, 0, 0, 1, 1, c.r, c.g, c.b, c.a); }
static void stroke(float x, float y, float w, float h, float lw, Col c)
{
    /* CoreGraphics strokes centre on the path */
    float hl = lw / 2;
    fill(x - hl, y - hl, w + lw, lw, c);
    fill(x - hl, y + h - hl, w + lw, lw, c);
    fill(x - hl, y + hl, lw, h - lw, c);
    fill(x + w - hl, y + hl, lw, h - lw, c);
}

/* string at (x, top y) in font pixels * scale; returns the advance */
static float text(const char *s, float x, float y, Col c, int small, float scale)
{
    if (!g_font_loaded) return 0;
    float pen = x;
    for (; *s; s++) {
        int ch = (unsigned char)*s;
        const Glyph *g = glyph(ch, small);
        if (g && g->bank < 2 && g_bank_tex[small][g->bank]) {
            int bh = g_bank_h[small][g->bank];
            float w = (float)(g->x1 - g->x0), h = (float)(g->y1 - g->y0);
            quad(g_bank_tex[small][g->bank], pen, y, w * scale, h * scale,
                 g->x0 / 96.0f, (float)g->y0 / bh, g->x1 / 96.0f, (float)g->y1 / bh, c.r, c.g, c.b, c.a);
            pen += (w + (small ? 1 : 2)) * scale;
        } else {
            pen += (small ? 7 : 9) * scale;
        }
    }
    return pen - x;
}

int overlay_init(void)
{
    romfont_load();
    g_prog = gl_program("overlay", VS2D, FS2D);
    if (!g_prog) return -1;
    g_u_screen = glGetUniformLocation(g_prog, "screen");
    glGenVertexArrays(1, &g_vao);
    glGenBuffers(1, &g_vbo);
    glBindVertexArray(g_vao);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(V2D), (void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(V2D), (void *)(2 * sizeof(float)));
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(V2D), (void *)(4 * sizeof(float)));
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    static const unsigned char white[4] = { 255, 255, 255, 255 };
    g_white = gl_texture_rgba(1, 1, white);
    for (int s = 0; s < 2; s++)
        for (int b = 0; b < 2; b++) {
            if (!g_bank_px[s][b] || !g_bank_h[s][b]) continue;
            int n = 96 * g_bank_h[s][b];
            unsigned char *rgba = (unsigned char *)malloc((size_t)n * 4);
            for (int i = 0; i < n; i++) {
                int v = g_bank_px[s][b][i] * 17;   /* 4-bit intensity -> alpha */
                rgba[4 * i] = rgba[4 * i + 1] = rgba[4 * i + 2] = 255;
                rgba[4 * i + 3] = (unsigned char)(v > 255 ? 255 : v);
            }
            g_bank_tex[s][b] = gl_texture_rgba(96, g_bank_h[s][b], rgba);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            free(rgba);
        }
    const char *bp = res_file("ui", "menu_bg.png");
    unsigned char *bg = bp ? png_load(bp, &g_menu_bg_w, &g_menu_bg_h) : NULL;
    if (bg) { g_menu_bg = gl_texture_rgba(g_menu_bg_w, g_menu_bg_h, bg); free(bg); }
    return 0;
}

/* ---------------------------------------------------------------- screens */

static int blink(void) { return ((long long)(now_s() * 2)) % 2 == 0; }

static const Col *C_gold(void) { static Col c = { 0.71f, 0.67f, 0.09f, 1 }; return &c; }      /* highlight 0x16 */
static const Col *C_silver(void) { static Col c = { 0.61f, 0.65f, 0.78f, 1 }; return &c; }    /* unselected */
static const Col *C_cyanw(void) { static Col c = { 0.69f, 0.82f, 0.91f, 1 }; return &c; }     /* banner text */
static const Col *C_dim(void) { static Col c = { 0.35f, 0.38f, 0.47f, 1 }; return &c; }       /* locked */

static void rom_text(const char *s, float x, float y_top, Col c, int small, float S)
{
    text(s, x, y_top, c, small, S);
}

static void menu_chrome(const char *title, float W, float H, float S)
{
    fill(0, 0, W, H, col(0, 0, 0.25f, 1));                                  /* navy backdrop */
    float bw = 390 * S, bh = 62 * S, bx = (W - bw) / 2, by = 7 * S;         /* banner (CG y = H - 69S) */
    fill(bx, by, bw, bh, col(0, 0.28f, 0.55f, 1));
    stroke(bx, by, bw, bh, 3 * S, col(0.65f, 0.68f, 0.72f, 1));
    rom_text(title, (W - romfont_width(title, 0) * S) / 2, 29 * S, *C_cyanw(), 0, S);
}

static void menu_items(const UIState *ui, float S)
{
    float x = 250 * S, rowH = 46 * S;
    for (int i = 0; i < ui->nItems; i++) {
        float y = 111 * S + i * rowH;
        int sel = i == ui->menuIndex, on = ui->itemEnabled[i];
        rom_text(ui->items[i], x, y, sel ? *C_gold() : (on ? *C_silver() : *C_dim()), 0, S);
    }
}

static void race_hud(const UIState *ui, float W, float H)
{
    float sc = H / 240.0f, x0 = (W - H * 4.0f / 3.0f) / 2.0f;   /* 4:3 area centred */
#define AT(X, YTOP, S, C, SMALL, SCALE) text((S), x0 + (X) * sc, (YTOP) * sc, (C), (SMALL), sc * 0.5f * (SCALE))
    Col gold = *C_gold(), silver = *C_silver(), dim = *C_dim();
    Col unlit = col(0.25f, 0.25f, 0.25f, 0.55f);
    char buf[600];
    if (ui->hleLabel[0]) {
        /* HLE view: the game's own frame (incl. its HUD) is on screen; labels only */
        const char *sep = strstr(ui->hleLabel, " - ");
        char a[600];
        snprintf(a, sizeof a, "%.*s", sep ? (int)(sep - ui->hleLabel) : (int)strlen(ui->hleLabel), ui->hleLabel);
        for (char *p = a; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
        AT(4, 204, a, gold, 1, 0.75f);
        if (sep) {
            snprintf(buf, sizeof buf, "%s", sep + 3);
            for (char *p = buf; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
            AT(4, 213, buf, gold, 1, 0.75f);
        }
        AT(4, 222, ui->audioLabel, dim, 1, 1.0f);
        snprintf(buf, sizeof buf, "%s", ui->debugLine);
        for (char *p = buf; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
        AT(4, 231, buf, dim, 1, 0.9f);
        return;
    }
    for (int i = 0; i < ui->nHudText; i++) {
        const GcbText *t = &ui->hudText[i];
        char s[9];
        memcpy(s, t->s, 8); s[8] = 0;
        int small = t->font == 12;
        Col c = t->color == 0 ? unlit : (t->color == 14 ? gold : col(0.85f, 0.9f, 0.95f, 1));
        AT((float)t->x, (float)t->y, s, c, small, 1.0f);
    }
    /* stand-in LAP / POS block (top right), ROM font */
    if (!strcmp(ui->venueKind, "RACE")) {
        snprintf(buf, sizeof buf, "LAP %d/%d", ui->lap < ui->totalLaps ? ui->lap : ui->totalLaps, ui->totalLaps);
        AT(258, 16, buf, silver, 1, 1.0f);
        snprintf(buf, sizeof buf, "POS %d/%d", ui->position, ui->totalCars);
        AT(258, 28, buf, silver, 1, 1.0f);
    } else {
        AT(258, 16, ui->venueKind, silver, 1, 1.0f);
    }
    /* ROM minimap raster (CI4 -> 2 grey levels); dots = stand-in */
    if (ui->minimapSize > 0) {
        int n = ui->minimapSize;
        float px = sc, ox = x0 + 250 * sc, oy = 74 * sc;   /* texture row 0 = top of the sprite */
        for (int r = 0; r < n; r++)
            for (int c = 0; c < n; c++)
                if (ui->minimap[r * n + c]) fill(ox + c * px, oy + r * px, px, px, col(0.85f, 0.85f, 0.85f, 0.85f));
        for (int i = 0; i < ui->nDots; i++) {
            Col dc = ui->dots[i].me ? col(0, 0, 1, 1) : col(1, 0, 1, 1);
            fill(ox + ui->dots[i].x * px - 2 * px, oy + (ui->dots[i].y + 1) * px - 2 * px, 4 * px, 4 * px, dc);
        }
    }
    AT(4, 213, "SCENE: STAND-IN MESHES + HOST CAMERA, INTERPOLATED (G = GAME'S OWN FRAME VIA HLE)", dim, 1, 1.0f);
    AT(4, 222, ui->audioLabel, dim, 1, 1.0f);
    snprintf(buf, sizeof buf, "%s", ui->debugLine);
    for (char *p = buf; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
    AT(4, 231, buf, dim, 1, 0.9f);
#undef AT
}

static void main_menu(float W, float H, float S)
{
    if (g_menu_bg) {
        /* the real menu display list rendered by the mini-RDP interpreter (ROM data) */
        float bw = H * 4.0f / 3.0f;
        quad(g_menu_bg, (W - bw) / 2, 0, bw, H, 0, 0, 1, 1, 1, 1, 1, 1);
    }
    /* DECOMPILED menu_draw_main_menu (0x803ADDA8): N64 320x240 in a centred 4:3 area */
    float Sy = H / 240.0f, Sx = (H * 4.0f / 3.0f) / 320.0f, xoff = (W - H * 4.0f / 3.0f) / 2.0f;
    static FeCmd cmds[256];
    int n = fe_bridge_main_menu_cmds(cmds, 256);
    for (int i = 0; i < n; i++) {
        const FeCmd *c = &cmds[i];
        Col color = c->color == 0x16 ? *C_gold() : c->color == 3 ? *C_dim() : c->color == 0 ? col(0.35f, 0.35f, 0.42f, 1) : *C_silver();
        float alpha = c->alpha < 0.15f ? 0.15f : (c->alpha > 1 ? 1 : c->alpha);
        switch (c->type) {
        case 0: {   /* text: ROM y is the glyph top */
            int small = c->font != 13;
            float x = xoff + c->x * Sx;
            if (c->centered) x -= romfont_width(c->str, small) * Sy / 2;
            text(c->str, x, c->y * Sy, with_a(color, alpha), small, Sy);
            break;
        }
        case 1:     /* underline bar under the row */
            fill(xoff + c->x * Sx, c->y * Sy - 2 * Sy, 96 * Sx, 2 * Sy, col(0.88f, 0.88f, 0, alpha * 0.85f));
            break;
        case 2:     /* player-count quad: chrome box behind the number */
            stroke(xoff + c->x * Sx - 2 * Sy, c->y * Sy + Sy, 14 * Sy, 14 * Sy, 1.5f * Sy, with_a(*C_silver(), alpha * 0.6f));
            break;
        default: break;
        }
    }
    if (blink()) {
        const char *s = "PRESS START";
        rom_text(s, (W - romfont_width(s, 1) * S) / 2, 430 * S, *C_silver(), 1, S);
    }
}

void overlay_draw(const UIState *ui, int Wi, int Hi)
{
    if (!g_prog) return;
    float W = (float)Wi, H = (float)Hi, S = H / 480.0f;   /* N64-480p scale */
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(g_prog);
    glUniform2f(g_u_screen, W, H);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(g_vao);
    g_cur_tex = g_white;

    switch (ui->screen) {
    case UI_TITLE:
        if (blink()) {
            const char *s = "PRESS START";
            rom_text(s, (W - romfont_width(s, 0) * S) / 2, 386 * S, *C_gold(), 0, S);
        }
        break;
    case UI_MAINMENU:
        main_menu(W, H, S);
        break;
    case UI_MODESELECT:
        menu_chrome("START GAME", W, H, S);
        menu_items(ui, S);
        break;
    case UI_CARSELECT:
    case UI_TRACKSELECT: {
        menu_chrome(ui->screen == UI_CARSELECT ? "SELECT CAR" : "SELECT TRACK", W, H, S);
        /* DEBUG SELECTOR (the ROM car/track screens are not wired): compact list */
        float rowH = 21 * S, x = 210 * S;
        int first = ui->menuIndex - 8;
        if (first > ui->nItems - 17) first = ui->nItems - 17;
        if (first < 0) first = 0;
        for (int k = first; k < ui->nItems && k < first + 17; k++)
            rom_text(ui->items[k], x, 90 * S + (k - first) * rowH, k == ui->menuIndex ? *C_gold() : *C_silver(), 1, S);
        const char *note = ui->screen == UI_CARSELECT ? "DEBUG SELECTOR - CAR APPLIES ON TRACK 1" : "DEBUG SELECTOR - ROM START STATES";
        rom_text(note, (W - romfont_width(note, 1) * S) / 2, 450 * S, *C_dim(), 1, S);
        break;
    }
    case UI_RACE:
        race_hud(ui, W, H);
        break;
    case UI_RESULTS: {
        menu_chrome(!strcmp(ui->venueKind, "RACE") ? "RACE COMPLETE" : "SESSION OVER", W, H, S);
        static const char *pl[8] = { "1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH" };
        int k = ui->finishPosition - 1;
        if (k < 0) k = 0;
        if (k > 7) k = 7;
        char l1[64], l2[64];
        snprintf(l1, sizeof l1, "%s PLACE", pl[k]);
        rom_text(l1, (W - romfont_width(l1, 0) * S) / 2, 300 * S, *C_gold(), 0, S);
        float t = ui->finishTime;
        snprintf(l2, sizeof l2, "TIME %d:%04.1f", (int)t / 60, fmodf(t, 60.0f));
        rom_text(l2, (W - romfont_width(l2, 0) * S) / 2, 400 * S, *C_silver(), 0, S);
        if (blink()) {
            const char *s = "PRESS START";
            rom_text(s, (W - romfont_width(s, 1) * S) / 2, 440 * S, *C_gold(), 1, S);
        }
        break;
    }
    }
    flush();
    glBindVertexArray(0);
    glUseProgram(0);
    glDisable(GL_BLEND);
}
