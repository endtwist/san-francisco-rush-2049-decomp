/* tools/gate/crash_m64.c — crash10 emulator driver (docs/078). DEVELOPMENT ONLY.
 * An extended copy of tools/gate/emu/m64sf.c (docs/075) with the commands a wreck
 * capture needs (marked "crash10" below): a persistent pad word, a ring of the last
 * PRE polls and a per-poll RDRAM recorder (frame stream, see recwin).
 * Original header of m64sf.c follows.
 *
 * tools/gate/emu/m64sf.c — snapfree emulator driver (docs/075). DEVELOPMENT ONLY.
 *
 * Headless mupen64plus 2.6 (Homebrew) from POWER-ON, driven by a navigation
 * program evaluated in the frame callback (deterministic: no wall-clock sleeps),
 * input through sfinput.dylib (4 pads, no Controller Pak). Every change of the
 * game state word 0x801174B4 / request 0x801174B8 is logged with the VI frame.
 *
 * usage: m64sf ROM PROGRAM [CTLDIR]   (CTLDIR default /tmp/m64-snapfree: cfg/, home/)
 * program lines ('#' comments):
 * Time base: controller-1 polls (one per VI retrace, also during loads).
 *   wait STATE [N]            until u32 0x801174B4 == STATE, then N more polls
 *   waitreq REQ [N]           until u32 0x801174B8 == REQ, then N more frames
 *   frames N                  N frames
 *   press BTN N [PORT]        hold raw buttons BTN (hex: DR 01 DL 02 DD 04 DU 08 START 10
 *                             Z 20 B 40 A 80) for N frames, then 12 frames released
 *   poke ADDR VAL / pokeh / pokeb
 *   dump PATH                 8 MB RDRAM, de-swapped to N64 big-endian
 *   peek ADDR N               print N words at ADDR (hex) with the poll number
 *   watchdump ADDR MASK VAL PATH   until (u32 ADDR & MASK) == VAL, then dump
 *   watchne ADDR MASK VAL PATH     until (u32 ADDR & MASK) != VAL, then dump PATH (now) and
 *                                  PATH.prev (the RDRAM at the previous poll)
 *   shot PATH                 640x480 RGB raw (bottom-up)
 *   btn BTN N [PORT]          buttons = BTN for N polls, not released (load10)
 *   everydump ADDR MASK VAL N PREFIX  until (u32 ADDR & MASK) == VAL: dump every N polls to PREFIX_KK.bin
 *   quit
 * crash10 additions:
 *   hold VAL [PORT]           pad word (hex: buttons | stick x << 16 | stick y << 24) held until the next hold

 *   recwin PATH PRE POST ADDR MASK VAL
 *                             keep the last PRE polls in memory; when (u32 ADDR & MASK) != VAL (the trigger,
 *                             e.g. the player car's crash byte becoming non-zero), write PATH: a gzip
 *                             frame stream of the PRE ring polls, the trigger poll and POST more polls.
 *                             Frame = "CRF1" u32 poll, u32 state 0x801174B4, u32 pad[4], u32 trigger flag,
 *                             then 8 MB RDRAM (big-endian) XOR the previous frame's (first frame: XOR 0).
 *                             Pad words are those the game read at that poll.
 *   waitpoll N                until the poll counter reaches N (absolute)
 *   addf ADDR VAL             f32 at ADDR += VAL (decimal), e.g. lift a car (designed wreck)
 *   negf ADDR N               negate N consecutive f32 from ADDR (e.g. two rows of a rotation: upside down)
 *   setf ADDR VAL             f32 at ADDR = VAL
 *   ahead DST SRC DIST        head-on set-up (designed car-on-car wreck): car DST (index; records
 *                             0x8014A250 + i*0x808) is put DIST ft ahead of car SRC along SRC's forward
 *                             row (+0x2EC row 2), facing it (rows 0 and 2 of SRC's rotation negated:
 *                             180 deg about up), with SRC's velocity reversed (+0x220)
 * RDRAM dumps are written BIG-ENDIAN (N64 order), unlike the content tools. */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "mupen64plus/m64p_common.h"
#include "mupen64plus/m64p_frontend.h"
#include "mupen64plus/m64p_plugin.h"

typedef m64p_error (*pfn_CoreStartup)(int, const char*, const char*, void*, ptr_DebugCallback, void*, ptr_StateCallback);
typedef m64p_error (*pfn_CoreDoCommand)(m64p_command, int, void*);
typedef m64p_error (*pfn_CoreAttachPlugin)(m64p_plugin_type, m64p_dynlib_handle);
typedef void* (*pfn_DebugMemGetPointer)(int);
typedef m64p_error (*pfn_PluginStartup)(m64p_dynlib_handle, void*, ptr_DebugCallback);
static pfn_CoreDoCommand DoCommand;
static pfn_DebugMemGetPointer MemGetPointer;

volatile unsigned sf_buttons[4] __attribute__((visibility("default"), used));

static char g_prog[4096][320]; static int g_nprog, g_pc;
static unsigned g_frame, g_wait_until, g_release_at, g_polls, g_bg_release; static int g_bg_port;
static int g_quit, g_phase;
static unsigned g_last_st = 0xFFFFFFFF, g_last_rq = 0xFFFFFFFF;

static unsigned char *ram(void) { return (unsigned char *)MemGetPointer(M64P_DBG_PTR_RDRAM); }
#include <zlib.h>
/* crash10: frame recorder */
#define RAMSZ 0x800000u
static unsigned char **g_ring; static unsigned *g_ring_poll, *g_ring_state, (*g_ring_pad)[4];
static int g_ring_n, g_ring_head, g_ring_cnt, g_rec_post, g_rec_on, g_rec_done;
static gzFile g_rec_f; static unsigned char *g_rec_prev, *g_rec_tmp;
static unsigned g_hold[4], g_hold_set[4];
static void be_copy(unsigned char *dst)   /* RDRAM -> big-endian copy */
{
    unsigned char *r = ram();
    for (unsigned i = 0; i < RAMSZ; i += 4) { dst[i] = r[i + 3]; dst[i + 1] = r[i + 2]; dst[i + 2] = r[i + 1]; dst[i + 3] = r[i]; }
}
static void rec_frame(const unsigned char *be, unsigned poll, unsigned state, const unsigned *pad, unsigned trig)
{
    unsigned h[8] = { 0x31465243u /* "CRF1" LE */, poll, state, pad[0], pad[1], pad[2], pad[3], trig };
    gzwrite(g_rec_f, h, sizeof h);
    for (unsigned i = 0; i < RAMSZ; i++) g_rec_tmp[i] = be[i] ^ g_rec_prev[i];
    gzwrite(g_rec_f, g_rec_tmp, RAMSZ);
    memcpy(g_rec_prev, be, RAMSZ);
}
static unsigned rd32(unsigned a) { return *(unsigned *)(ram() + (a & 0x7FFFFC)); }

static void dump(const char *path)
{
    unsigned char *r = ram();
    unsigned char *b = malloc(0x800000);
    for (int i = 0; i < 0x800000; i += 4) { b[i] = r[i + 3]; b[i + 1] = r[i + 2]; b[i + 2] = r[i + 1]; b[i + 3] = r[i]; }
    FILE *o = fopen(path, "wb"); if (o) { fwrite(b, 1, 0x800000, o); fclose(o); }
    free(b);
    printf("DUMP frame=%u poll=%u state=0x%08X req=0x%08X %s\n", g_frame, g_polls, rd32(0x801174B4), rd32(0x801174B8), path);
}

/* one program step per call; returns 1 when the step is done */
static int step(const char *l)
{
    char op[32] = "", p[300] = ""; unsigned a = 0, b = 0, c = 0;
    sscanf(l, "%31s", op);
    if (!strcmp(op, "wait") || !strcmp(op, "waitreq")) {
        unsigned n = 0; sscanf(l, "%*s %x %u", &a, &n);
        if (!g_phase) { if (rd32(!strcmp(op, "wait") ? 0x801174B4 : 0x801174B8) != a) return 0; g_phase = 1; g_wait_until = g_polls + n; }
        return g_polls >= g_wait_until;
    }
    if (!strcmp(op, "frames")) {
        sscanf(l, "%*s %u", &a);
        if (!g_phase) { g_phase = 1; g_wait_until = g_polls + a; }
        return g_polls >= g_wait_until;
    }
    if (!strcmp(op, "tap")) {   /* tap BTN N [PORT]: hold N polls, released in the background */
        unsigned port = 0; sscanf(l, "%*s %x %u %u", &a, &b, &port);
        sf_buttons[port & 3] = a; g_bg_release = g_polls + b; g_bg_port = port & 3;
        return 1;
    }
    if (!strcmp(op, "press")) {
        unsigned port = 0; sscanf(l, "%*s %x %u %u", &a, &b, &port);
        if (!g_phase) { g_phase = 1; sf_buttons[port & 3] = a; g_release_at = g_polls + b; g_wait_until = g_release_at + 12; return 0; }
        if (g_polls >= g_release_at) sf_buttons[port & 3] = 0;
        return g_polls >= g_wait_until;
    }
    if (!strcmp(op, "btn")) {   /* btn BTN N [PORT]: buttons = BTN for N polls, no release (load10: cheat codes, holds) */
        unsigned port = 0; sscanf(l, "%*s %x %u %u", &a, &b, &port);
        if (!g_phase) { g_phase = 1; sf_buttons[port & 3] = a; g_wait_until = g_polls + b; }
        return g_polls >= g_wait_until;
    }
    if (!strcmp(op, "everydump")) {   /* everydump ADDR MASK VAL N PREFIX: until (u32 ADDR & MASK) == VAL, dump every N polls to PREFIX_KK.bin (load10) */
        static unsigned k, next;
        sscanf(l, "%*s %x %x %x %u %299s", &a, &b, &c, &k, p);
        static unsigned idx;
        if (!g_phase) { g_phase = 1; idx = 0; next = g_polls; }
        if ((rd32(a) & b) == c) return 1;
        if (g_polls >= next) { char pp[320]; snprintf(pp, sizeof pp, "%s_%02u.bin", p, idx++); dump(pp); next = g_polls + k; }
        return 0;
    }
    if (!strcmp(op, "poke") || !strcmp(op, "pokeh") || !strcmp(op, "pokeb")) {
        sscanf(l, "%*s %x %x", &a, &b);
        unsigned char *r = ram();
        if (!strcmp(op, "poke")) *(unsigned *)(r + (a & 0x7FFFFC)) = b;
        else if (!strcmp(op, "pokeh")) *(unsigned short *)(r + ((a & 0x7FFFFE) ^ 2)) = (unsigned short)b;
        else r[(a & 0x7FFFFF) ^ 3] = (unsigned char)b;
        printf("POKE frame=%u %s %08X %X\n", g_frame, op, a, b);
        return 1;
    }
    if (!strcmp(op, "dump")) { sscanf(l, "%*s %299s", p); dump(p); return 1; }
    if (!strcmp(op, "peek")) {   /* peek ADDR N: N words at this poll (hex) */
        sscanf(l, "%*s %x %u", &a, &b);
        printf("PEEK poll=%u state=0x%08X %08X:", g_polls, rd32(0x801174B4), a);
        for (unsigned i = 0; i < b && i < 64; i++) printf(" %08X", rd32(a + 4 * i));
        printf("\n");
        return 1;
    }
    if (!strcmp(op, "watchdump")) {
        sscanf(l, "%*s %x %x %x %299s", &a, &b, &c, p);
        if ((rd32(a) & b) != c) return 0;
        dump(p); return 1;
    }
    if (!strcmp(op, "watchne")) {
        static unsigned char *prev;
        if (!prev) prev = malloc(0x800000);
        sscanf(l, "%*s %x %x %x %299s", &a, &b, &c, p);
        if ((rd32(a) & b) == c) { memcpy(prev, ram(), 0x800000); return 0; }
        dump(p);
        char pp[320]; snprintf(pp, sizeof pp, "%s.prev", p);
        unsigned char *cur = malloc(0x800000); memcpy(cur, ram(), 0x800000);
        memcpy(ram(), prev, 0x800000); dump(pp); memcpy(ram(), cur, 0x800000); free(cur);
        return 1;
    }
    if (!strcmp(op, "shot")) {
        sscanf(l, "%*s %299s", p);
        static unsigned char buf[640 * 480 * 4];
        DoCommand(M64CMD_READ_SCREEN, 1, buf);
        FILE *o = fopen(p, "wb"); if (o) { fwrite(buf, 1, 640 * 480 * 3, o); fclose(o); }
        printf("SHOT frame=%u %s\n", g_frame, p);
        return 1;
    }
    if (!strcmp(op, "quit")) { g_quit = 1; return 1; }
    if (!strcmp(op, "hold")) {   /* crash10 */
        unsigned port = 0; sscanf(l, "%*s %x %u", &a, &port);
        g_hold[port & 3] = a; g_hold_set[port & 3] = 1; sf_buttons[port & 3] = a;
        printf("HOLD poll=%u port=%u %08X\n", g_polls, port & 3, a);
        return 1;
    }
    if (!strcmp(op, "addf") || !strcmp(op, "negf") || !strcmp(op, "setf")) {   /* crash10 */
        float v = 0; unsigned n = 1; sscanf(l, "%*s %x", &a);
        if (!strcmp(op, "negf")) sscanf(l, "%*s %*x %u", &n); else sscanf(l, "%*s %*x %f", &v);
        for (unsigned i = 0; i < n; i++) {
            unsigned *w = (unsigned *)(ram() + ((a + 4 * i) & 0x7FFFFC)); float f; memcpy(&f, w, 4);
            if (!strcmp(op, "addf")) f += v; else if (!strcmp(op, "negf")) f = -f; else f = v;
            memcpy(w, &f, 4);
        }
        printf("POKEF poll=%u %s %08X %g x%u\n", g_polls, op, a, v, n);
        return 1;
    }
    if (!strcmp(op, "ahead")) {   /* crash10 */
        unsigned dst, src; float dist;
        sscanf(l, "%*s %u %u %f", &dst, &src, &dist);
        unsigned cd = 0x8014A250u + dst * 0x808u, cs = 0x8014A250u + src * 0x808u;
        float v[9], M[9], P[3], V[3];
        #define RF(ad) ({ float _f; memcpy(&_f, ram() + ((ad) & 0x7FFFFC), 4); _f; })
        #define WF(ad, val) do { float _f = (val); memcpy(ram() + ((ad) & 0x7FFFFC), &_f, 4); } while (0)
        for (int i = 0; i < 9; i++) M[i] = RF(cs + 0x2EC + 4 * i);
        for (int i = 0; i < 3; i++) { P[i] = RF(cs + 0x22C + 4 * i); V[i] = RF(cs + 0x220 + 4 * i); }
        for (int i = 0; i < 3; i++) WF(cd + 0x22C + 4 * i, P[i] + dist * M[6 + i]);
        for (int i = 0; i < 9; i++) v[i] = (i < 3 || i >= 6) ? -M[i] : M[i];
        for (int i = 0; i < 9; i++) WF(cd + 0x2EC + 4 * i, v[i]);
        for (int i = 0; i < 3; i++) WF(cd + 0x220 + 4 * i, -V[i]);
        printf("AHEAD poll=%u car %u -> %.1f ft ahead of car %u (%.1f %.1f %.1f) v (%.1f %.1f %.1f)\n", g_polls, dst, dist, src,
               P[0] + dist * M[6], P[1] + dist * M[7], P[2] + dist * M[8], -V[0], -V[1], -V[2]);
        #undef RF
        #undef WF
        return 1;
    }
    if (!strcmp(op, "waitpoll")) { sscanf(l, "%*s %u", &a); return g_polls >= a; }
    if (!strcmp(op, "recwin")) {   /* crash10 */
        unsigned pre = 0, post = 0;
        sscanf(l, "%*s %299s %u %u %x %x %x", p, &pre, &post, &a, &b, &c);
        if (!g_phase) {
            g_phase = 1;
            g_ring_n = (int)pre + 1; g_ring_head = 0; g_ring_cnt = 0; g_rec_on = 0; g_rec_done = 0; g_rec_post = (int)post;
            g_ring = calloc((size_t)g_ring_n, sizeof *g_ring);
            for (int i = 0; i < g_ring_n; i++) g_ring[i] = malloc(RAMSZ);
            g_ring_poll = calloc((size_t)g_ring_n, sizeof(unsigned)); g_ring_state = calloc((size_t)g_ring_n, sizeof(unsigned));
            g_ring_pad = calloc((size_t)g_ring_n, sizeof *g_ring_pad);
            g_rec_prev = calloc(1, RAMSZ); g_rec_tmp = malloc(RAMSZ);
            g_rec_f = gzopen(p, "wb1");
        }
        /* this poll's RDRAM (state after the previous frame's code; pads = this poll's) */
        if (!g_rec_on) {
            int slot = g_ring_head; be_copy(g_ring[slot]);
            g_ring_poll[slot] = g_polls; g_ring_state[slot] = rd32(0x801174B4);
            for (int k = 0; k < 4; k++) g_ring_pad[slot][k] = sf_buttons[k];
            g_ring_head = (g_ring_head + 1) % g_ring_n; if (g_ring_cnt < g_ring_n) g_ring_cnt++;
            if ((rd32(a) & b) != c) {
                g_rec_on = 1;
                int first = (g_ring_head - g_ring_cnt + g_ring_n) % g_ring_n;
                for (int i = 0; i < g_ring_cnt; i++) {
                    int s = (first + i) % g_ring_n;
                    rec_frame(g_ring[s], g_ring_poll[s], g_ring_state[s], g_ring_pad[s], i == g_ring_cnt - 1);
                }
                printf("TRIGGER poll=%u frame=%u ring=%d %08X=%08X\n", g_polls, g_frame, g_ring_cnt, a, rd32(a));
                for (int i = 0; i < g_ring_n; i++) free(g_ring[i]);
                free(g_ring); g_ring = NULL;
            }
            return 0;
        }
        {
            static unsigned char *cur; if (!cur) cur = malloc(RAMSZ);
            unsigned char *r = ram();
            for (unsigned i = 0; i < RAMSZ; i += 4) { cur[i] = r[i + 3]; cur[i + 1] = r[i + 2]; cur[i + 2] = r[i + 1]; cur[i + 3] = r[i]; }
            unsigned pad[4]; for (int k = 0; k < 4; k++) pad[k] = sf_buttons[k];
            rec_frame(cur, g_polls, rd32(0x801174B4), pad, 0);
        }
        if (--g_rec_post <= 0) { gzclose(g_rec_f); g_rec_f = NULL; printf("RECEND poll=%u %s\n", g_polls, p); return 1; }
        return 0;
    }
    fprintf(stderr, "crash_m64: bad program line: %s\n", l);
    g_quit = 1; return 1;
}


/* called by sfinput.dylib on every controller-1 poll (the sim thread reads the pads
 * once per VI retrace, also while a load runs and no frame is swapped) */
void sf_tick(void) __attribute__((visibility("default"), used));
void sf_tick(void)
{
    g_polls++;
    unsigned st = rd32(0x801174B4), rq = rd32(0x801174B8);
    if (st != g_last_st || rq != g_last_rq) {
        printf("STATE frame=%u poll=%u state=0x%08X req=0x%08X frames=%u\n", g_frame, g_polls, st, rq, rd32(0x80142AFC));
        g_last_st = st; g_last_rq = rq;
    }
    if (g_bg_release && g_polls >= g_bg_release) { sf_buttons[g_bg_port] = 0; g_bg_release = 0; }
    for (int k = 0; k < 4; k++) if (g_hold_set[k] && !(g_bg_release && g_bg_port == k)) sf_buttons[k] = g_hold[k];   /* crash10 */
    while (!g_quit && g_pc < g_nprog) {
        if (!step(g_prog[g_pc])) break;
        g_pc++; g_phase = 0;
    }
    if (g_pc >= g_nprog) g_quit = 1;
    fflush(stdout);
}

static void FrameCallback(unsigned frame)
{
    g_frame = frame;
    if (g_quit) DoCommand(M64CMD_STOP, 0, NULL);
}

static void DebugCallback(void *ctx, int level, const char *msg) { (void)ctx; if (level <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", level, msg); }
static void StateCallback(void *ctx, m64p_core_param p, int v) { (void)ctx; (void)p; (void)v; }
static void *sym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) { fprintf(stderr, "missing %s\n", n); exit(1); } return p; }

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: m64sf ROM PROGRAM [CTLDIR]\n"); return 1; }
    const char *ctl = argc > 3 ? argv[3] : "/tmp/m64-snapfree";
    FILE *pf = fopen(argv[2], "r"); if (!pf) { fprintf(stderr, "no program\n"); return 1; }
    char line[320];
    while (fgets(line, sizeof line, pf) && g_nprog < 4096) {
        char *h = strchr(line, '#'); if (h) *h = 0;
        line[strcspn(line, "\r\n")] = 0;
        char *s = line; while (*s == ' ' || *s == '\t') s++;
        if (*s) strcpy(g_prog[g_nprog++], s);
    }
    fclose(pf);
    char cfg[512], inp[512]; snprintf(cfg, sizeof cfg, "%s/cfg", ctl); snprintf(inp, sizeof inp, "%s/sfinput.dylib", ctl);
    void *core = dlopen("/opt/homebrew/opt/mupen64plus/lib/libmupen64plus.dylib", RTLD_NOW);
    if (!core) { fprintf(stderr, "dlopen core: %s\n", dlerror()); return 1; }
    pfn_CoreStartup Startup = (pfn_CoreStartup)sym(core, "CoreStartup");
    DoCommand = (pfn_CoreDoCommand)sym(core, "CoreDoCommand");
    pfn_CoreAttachPlugin Attach = (pfn_CoreAttachPlugin)sym(core, "CoreAttachPlugin");
    MemGetPointer = (pfn_DebugMemGetPointer)sym(core, "DebugMemGetPointer");
    FILE *rf = fopen(argv[1], "rb"); if (!rf) { fprintf(stderr, "no ROM\n"); return 1; }
    fseek(rf, 0, SEEK_END); long rlen = ftell(rf); fseek(rf, 0, SEEK_SET);
    unsigned char *rom = malloc(rlen); if (fread(rom, 1, rlen, rf) != (size_t)rlen) return 1; fclose(rf);
    if (Startup(0x020000, cfg, "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, DebugCallback, NULL, StateCallback) != M64ERR_SUCCESS) { fprintf(stderr, "startup fail\n"); return 1; }
    if (DoCommand(M64CMD_ROM_OPEN, (int)rlen, rom) != M64ERR_SUCCESS) { fprintf(stderr, "rom open fail\n"); return 1; }
    const char *plugins[] = { "/opt/homebrew/lib/mupen64plus/mupen64plus-video-glide64mk2.dylib", inp,
                              "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
    m64p_plugin_type types[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
    for (int i = 0; i < 3; i++) {
        void *h = dlopen(plugins[i], RTLD_NOW); if (!h) { fprintf(stderr, "dlopen %s: %s\n", plugins[i], dlerror()); return 1; }
        pfn_PluginStartup ps = (pfn_PluginStartup)dlsym(h, "PluginStartup");
        if (ps && ps(core, NULL, DebugCallback) != M64ERR_SUCCESS) { fprintf(stderr, "plugin startup fail %s\n", plugins[i]); return 1; }
        if (Attach(types[i], h) != M64ERR_SUCCESS) { fprintf(stderr, "attach fail %s\n", plugins[i]); return 1; }
    }
    DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
    int lim = 0;
    DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
    m64p_error e = DoCommand(M64CMD_EXECUTE, 0, NULL);
    printf("END frame=%u pc=%d/%d rc=%d\n", g_frame, g_pc, g_nprog, (int)e);
    DoCommand(M64CMD_STOP, 0, NULL);
    ((void (*)(void))sym(core, "CoreShutdown"))();
    return 0;
}
