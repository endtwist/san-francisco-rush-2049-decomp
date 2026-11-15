/* test_hud.c — validation of gamecore/hud (docs/049).
 *  A. hud_minimap_raster: texture bytes == RDRAM texture (Track 1, Track 4 dumps),
 *     element x/y == RDRAM, redraw flag cleared.
 *  B. hud_speedo_digits / hud_elapsed_time: the full sequence of text-system calls
 *     (font ids, width queries, colours, draw_text x/y/string, depth) equals the
 *     exec-breakpoint trace (fixtures/hud_text_expect.txt) for every traced frame.
 *     Per-frame inputs (game_car[0].F8 raw speed, race clock f32) are the values the
 *     ROM loaded at call time (trace bps 0x800EFA70 / 0x80107698). */
#include "hud.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

typedef struct { u32 addr, len; } Seg;
typedef struct { u32 nseg, nfr, stride; Seg seg[64]; u32* frame; u8* data; } Fix;
static int fix_load(const char* path, Fix* fx)
{
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    u8* b = malloc((size_t)n);
    if (fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); return -1; }
    fclose(f);
    if (memcmp(b, "HIFX", 4)) return -1;
    u32 o = 4; fx->nseg = gc_be32(b + o); o += 4; fx->stride = 0;
    for (u32 i = 0; i < fx->nseg; i++) {
        fx->seg[i].addr = gc_be32(b + o); fx->seg[i].len = gc_be32(b + o + 4); o += 8;
        fx->stride += fx->seg[i].len;
    }
    fx->nfr = gc_be32(b + o); o += 4;
    fx->frame = malloc(fx->nfr * sizeof(u32));
    fx->data = malloc((size_t)fx->nfr * fx->stride);
    for (u32 k = 0; k < fx->nfr; k++) {
        fx->frame[k] = gc_be32(b + o); o += 4;
        memcpy(fx->data + (size_t)k * fx->stride, b + o, fx->stride); o += fx->stride;
    }
    free(b);
    return 0;
}
static void fix_apply(const Fix* fx, u32 k)
{
    const u8* p = fx->data + (size_t)k * fx->stride;
    for (u32 i = 0; i < fx->nseg; i++) { gc_write(fx->seg[i].addr, p, fx->seg[i].len); p += fx->seg[i].len; }
}

/* ---- A. minimap ---------------------------------------------------------- */
static void test_map(const char* dir, const char* tag)
{
    char p[1024]; Fix fx; unsigned obj = 0, tex = 0; int W = 0;
    snprintf(p, sizeof p, "%s/hud_map_%s.hifx", dir, tag);
    if (fix_load(p, &fx)) { printf("SKIP: missing %s\n", p); return; }
    snprintf(p, sizeof p, "%s/hud_map_%s.txt", dir, tag);
    FILE* f = fopen(p, "r"); char ln[512];
    while (f && fgets(ln, sizeof ln, f)) { sscanf(ln, "obj %x", &obj); sscanf(ln, "tex %x", &tex); sscanf(ln, "W %d", &W); }
    if (f) fclose(f);
    gc_rdram_clear();
    fix_apply(&fx, 0);
    u32 bytes = (u32)(W * W / 2);
    u8* want = malloc(bytes);
    gc_read(tex, want, bytes);
    s16 wx = gc_rs16(obj + HUD_OBJ_X), wy = gc_rs16(obj + HUD_OBJ_Y);
    memset(gc_ptr(tex, bytes), 0x5A, bytes);           /* poison: output must be fully rewritten */
    gc_w16(obj + HUD_OBJ_X, 0x7777); gc_w16(obj + HUD_OBJ_Y, 0x7777);
    gc_w32(obj + HUD_OBJ_FLAGS, gc_r32(obj + HUD_OBJ_FLAGS) | 0x10);   /* request redraw */
    u32 fl0 = gc_r32(obj + HUD_OBJ_FLAGS);
    hud_minimap_raster(obj);
    u32 diff = 0;
    for (u32 i = 0; i < bytes; i++) diff += gc_r8(tex + i) != want[i];
    char what[128];
    snprintf(what, sizeof what, "minimap %s: %u-byte texture identical to RDRAM (diff %u)", tag, bytes, diff);
    GC_CHECK(diff == 0, what);
    snprintf(what, sizeof what, "minimap %s: element x,y = (%d,%d)", tag, wx, wy);
    GC_CHECK(gc_rs16(obj + HUD_OBJ_X) == wx && gc_rs16(obj + HUD_OBJ_Y) == wy, what);
    GC_CHECK_U32(gc_r32(obj + HUD_OBJ_FLAGS), fl0 & 0xF, "minimap redraw flag cleared");
    printf("minimap %s: %u bytes, %d px, diff %u\n", tag, bytes, W, diff);
    free(want);
}

/* ---- B. text HUD --------------------------------------------------------- */
#define MAXL 400
typedef struct { char ln[MAXL][96]; int n; int font, spacing; } Rec;
static void rec(Rec* r, const char* fmt, ...)
{
    if (r->n >= MAXL) return;
    va_list ap; va_start(ap, fmt); vsnprintf(r->ln[r->n++], 96, fmt, ap); va_end(ap);
}
/* Font answers = values the ROM's (undecompiled) text system returned in the trace;
 * every answer is re-checked because the sink logs it into the compared stream. */
static s32 s_set_font(void* u, s32 id) { Rec* r = u; s32 o = r->font; r->font = id; rec(r, "FONT %d", id); return o; }
static s32 s_width(void* u, s32 ch)
{
    Rec* r = u; s32 w = -1;
    if (r->font == 4 && ch == '8') w = 11;
    if (r->font == 1 && ch == '8') w = 9;
    if (r->font == 1 && ch == ':' && r->spacing == 0) w = 2;
    rec(r, "WIDTH %d", w);
    return w;
}
static void s_hdr(void* u, u8* b2, u8* b3)
{
    Rec* r = u; *b2 = 0; *b3 = 0;
    if (r->font == 4) { *b2 = 17; *b3 = 5; }
    rec(r, "FONTHDR %d %d", *b2, *b3);
}
static s32 s_spacing(void* u, s32 v) { Rec* r = u; s32 o = r->spacing; r->spacing = v; rec(r, "SPACING %d", v); return o; }
static void s_color(void* u, s32 c) { rec(u, "COLOR %d", c); }
static void s_text(void* u, s16 x, s16 y, const char* s) { rec(u, "TEXT %d %d %s", x, y, s); }
static void s_depth(void* u, f32 v) { rec(u, "DEPTH %08x", gc_bits_from_f32(v)); }

typedef struct { int frame; char who[8]; char body[96]; } Ev;
static Ev* ev; static int nev;

static int run_frames(const char* who, Fix* st)
{
    int frames = 0, ok = 0;
    for (int i = 0; i < nev; ) {
        if (strcmp(ev[i].who, who) || strncmp(ev[i].body, "CALL", 4)) { i++; continue; }
        int fr = ev[i].frame, j = i + 1;
        Rec r; memset(&r, 0, sizeof r); r.spacing = 1;
        gc_rdram_clear();
        fix_apply(st, 0);
        const char* want[MAXL]; int nw = 0;
        for (; j < nev && ev[j].frame == fr && !(strcmp(ev[j].who, who) == 0 && !strncmp(ev[j].body, "CALL", 4)); j++) {
            if (strcmp(ev[j].who, who)) continue;
            int sp; unsigned tb;
            if (sscanf(ev[j].body, "IN_SPEED %d", &sp) == 1) { gc_w16(HUD_A_GAME_CAR + 0xF8, (u16)sp); continue; }
            if (sscanf(ev[j].body, "IN_TIME %x", &tb) == 1) { gc_w32(HUD_A_RACE_TIME, tb); continue; }
            if (nw < MAXL) want[nw++] = ev[j].body;
        }
        HudTextSink t = { &r, s_set_font, s_width, s_hdr, s_spacing, s_color, s_text, s_depth };
        if (!strcmp(who, "speedo")) hud_speedo_digits(0x80146350u, &t);
        else hud_elapsed_time(0x80146A90u, &t);
        frames++;
        int good = (r.n == nw);
        for (int k = 0; good && k < nw; k++) good = !strcmp(r.ln[k], want[k]);
        gc_test_checks++;
        if (good) ok++;
        else {
            gc_test_failures++;
            if (gc_test_failures < 6) {
                fprintf(stderr, "  %s frame %d mismatch (ours %d calls, trace %d)\n", who, fr, r.n, nw);
                for (int k = 0; k < (r.n > nw ? r.n : nw) && k < 40; k++)
                    fprintf(stderr, "    %-28s | %s\n", k < r.n ? r.ln[k] : "-", k < nw ? want[k] : "-");
            }
        }
        i = j;
    }
    printf("%s: %d/%d traced frames reproduce the exact text-call sequence\n", who, ok, frames);
    return frames;
}

int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : "fixtures";
    gc_rdram_init();
    test_map(dir, "t1");
    test_map(dir, "t4");

    char p[1024]; Fix st;
    snprintf(p, sizeof p, "%s/hud_text_static.hifx", dir);
    if (fix_load(p, &st)) { printf("SKIP: missing %s\n", p); return gc_test_summary("gamecore/hud"); }
    snprintf(p, sizeof p, "%s/hud_text_expect.txt", dir);
    FILE* f = fopen(p, "r");
    if (!f) { printf("SKIP: missing %s\n", p); return gc_test_summary("gamecore/hud"); }
    ev = malloc(sizeof(Ev) * 40000);
    char ln[256];
    while (fgets(ln, sizeof ln, f) && nev < 40000) {
        if (ln[0] == '#') continue;
        ln[strcspn(ln, "\n")] = 0;
        Ev e; int off = 0;
        if (sscanf(ln, "%d %7s %n", &e.frame, e.who, &off) < 2) continue;
        snprintf(e.body, sizeof e.body, "%s", ln + off);
        ev[nev++] = e;
    }
    fclose(f);
    int a = run_frames("speedo", &st);
    int b = run_frames("clock", &st);
    GC_CHECK(a >= 300 && b >= 300, ">= 300 traced frames per text element");
    /* pure helpers */
    char d[3]; hud_speed_digits(113.0f * gc_f32_from_bits(0x3F800000u), d);
    GC_CHECK(d[0] == '1' && d[1] == '1' && d[2] == '3', "hud_speed_digits(113)");
    return gc_test_summary("gamecore/hud");
}
