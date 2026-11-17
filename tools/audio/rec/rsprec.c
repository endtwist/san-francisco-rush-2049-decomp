/* rsprec (tools/audio/rec): mupen64plus RSP plugin that RECORDS every MusyX
 * audio task and forwards all work to the real RSP plugin ($M64REC_RSP, default
 * Homebrew mupen64plus-rsp-hle).
 *
 * Purpose: a validation dataset for the high-level mixer (game/audio/
 * mixer.c, references/audio-musyx.md). For each audio task (OSTask type 2) it writes the
 * CPU->RSP inputs the game built in RDRAM (SFD blocks, the per-voice codebook
 * and sample-cache bytes the voices point at, the state block and delay-effect
 * parameters), runs the real plugin, then records the 192-frame stereo block
 * the plugin wrote to each SFD's output buffer. The forwarded plugin is the
 * GPL HLE: its output is used as a COMPARISON REFERENCE only; no code from it
 * is copied anywhere.
 *
 * Output: $M64REC_DIR/tasks.bin, a stream of records
 *   u32 'MTSK', u32 task_no, u32 current_song (RDRAM 0x80110240),
 *   u32 data_ptr, u32 data_size, u32 nchunks,
 *   nchunks x { u32 addr (physical), u32 len, u32 phase (0 = before the RSP
 *               ran, 1 = after), len bytes big-endian (N64 byte order) }
 * all u32 little-endian (host). Mupen RDRAM is host-endian per 32-bit word:
 * the N64 byte at a is RDRAM[a ^ 3].
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define M64P_PLUGIN_PROTOTYPES 1
#include "m64p_types.h"
#include "m64p_plugin.h"
#include "m64p_common.h"

static void *g_h;
static unsigned int (*f_DoRspCycles)(unsigned int);
static void (*f_InitiateRSP)(RSP_INFO, unsigned int *);
static void (*f_RomClosed)(void);
static m64p_error (*f_Startup)(m64p_dynlib_handle, void *, void (*)(void *, int, const char *));
static m64p_error (*f_Shutdown)(void);
static RSP_INFO g_info;
static FILE *g_out;
static uint32_t g_tasks;

static void load_real(void)
{
    if (g_h) return;
    const char *p = getenv("M64REC_RSP");
    if (!p) p = "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib";
    g_h = dlopen(p, RTLD_NOW | RTLD_LOCAL);
    if (!g_h) { fprintf(stderr, "[rsprec] dlopen %s: %s\n", p, dlerror()); exit(1); }
    f_DoRspCycles = (unsigned int (*)(unsigned int))dlsym(g_h, "DoRspCycles");
    f_InitiateRSP = (void (*)(RSP_INFO, unsigned int *))dlsym(g_h, "InitiateRSP");
    f_RomClosed = (void (*)(void))dlsym(g_h, "RomClosed");
    f_Startup = (m64p_error (*)(m64p_dynlib_handle, void *, void (*)(void *, int, const char *)))dlsym(g_h, "PluginStartup");
    f_Shutdown = (m64p_error (*)(void))dlsym(g_h, "PluginShutdown");
}

EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle core, void *ctx, void (*dbg)(void *, int, const char *))
{
    load_real();
    const char *d = getenv("M64REC_DIR");
    char path[600];
    snprintf(path, sizeof path, "%s/tasks.bin", d ? d : ".");
    g_out = fopen(path, "wb");
    if (!g_out) fprintf(stderr, "[rsprec] cannot open %s\n", path);
    return f_Startup ? f_Startup(core, ctx, dbg) : M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginShutdown(void)
{
    if (g_out) { fclose(g_out); g_out = NULL; }
    fprintf(stderr, "[rsprec] %u audio tasks recorded\n", g_tasks);
    return f_Shutdown ? f_Shutdown() : M64ERR_SUCCESS;
}
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *a, const char **n, int *caps)
{
    if (t) *t = M64PLUGIN_RSP;
    if (v) *v = 0x020000;
    if (a) *a = 0x020000;
    if (n) *n = "rsprec";
    if (caps) *caps = 0;
    return M64ERR_SUCCESS;
}
EXPORT void CALL InitiateRSP(RSP_INFO info, unsigned int *cc) { g_info = info; f_InitiateRSP(info, cc); }
EXPORT void CALL RomClosed(void) { if (g_out) fflush(g_out); if (f_RomClosed) f_RomClosed(); }

/* ---- chunk buffer ---- */
typedef struct { uint32_t addr, len, phase; } Chunk;
static Chunk g_ch[512];
static uint32_t g_nch;
static uint8_t g_bytes[4u << 20];
static uint32_t g_nbytes;

static uint8_t rb(uint32_t a) { return g_info.RDRAM[(a & 0x7FFFFF) ^ 3]; }
static uint32_t r32(uint32_t a) { return (uint32_t)rb(a) << 24 | (uint32_t)rb(a + 1) << 16 | (uint32_t)rb(a + 2) << 8 | rb(a + 3); }
static uint16_t r16(uint32_t a) { return (uint16_t)(rb(a) << 8 | rb(a + 1)); }
static int valid(uint32_t a, uint32_t len) { a &= 0x1FFFFFFF; return len && a < 0x800000 && a + len <= 0x800000; }

static void add(uint32_t addr, uint32_t len, uint32_t phase)
{
    addr &= 0x1FFFFFFF;
    if (!valid(addr, len) || g_nch >= 512 || g_nbytes + len > sizeof g_bytes) return;
    g_ch[g_nch].addr = addr; g_ch[g_nch].len = len; g_ch[g_nch].phase = phase; g_nch++;
    for (uint32_t i = 0; i < len; i++) g_bytes[g_nbytes++] = rb(addr + i);
}

#define SFD_BYTES 0xA10u
#define STATE_BYTES 0x400u

EXPORT unsigned int CALL DoRspCycles(unsigned int cycles)
{
    uint32_t type = *(uint32_t *)(g_info.DMEM + 0xFC0);
    if (type != 2 || !g_out) return f_DoRspCycles(cycles);
    uint32_t data_ptr = *(uint32_t *)(g_info.DMEM + 0xFF0) & 0x1FFFFFFF;
    uint32_t data_size = *(uint32_t *)(g_info.DMEM + 0xFF4);
    if (data_size > 8) data_size = 8;
    g_nch = 0; g_nbytes = 0;
    uint32_t outs[8] = {0}, states[8] = {0};
    for (uint32_t s = 0; s < data_size; s++) {
        uint32_t sfd = data_ptr + s * SFD_BYTES;
        add(sfd, SFD_BYTES, 0);
        uint32_t st = r32(sfd + 8) & 0x1FFFFFFF, fx = r32(sfd + 0xC) & 0x1FFFFFFF;
        states[s] = st;
        add(st, STATE_BYTES, 0);
        if (fx) add(fx, 0x100, 0);
        for (uint32_t v = 0; v < 32; v++) {
            uint32_t vp = sfd + 0x10 + v * 0x50;
            uint32_t tbl = r32(vp + 0x40) & 0x1FFFFFFF;
            for (int c = 0; c < 2; c++) {
                uint32_t cs = vp + 0x24 + c * 12;
                uint32_t p1 = r32(cs) & 0x1FFFFFFF, p2 = r32(cs + 4) & 0x1FFFFFFF;
                uint16_t s1 = r16(cs + 8), s2 = r16(cs + 10);
                if (s1) add(p1, s1, 0);
                if (s2) add(p2, s2, 0);
            }
            if (r16(vp + 0x24 + 8) && tbl) add(tbl, 0x100, 0);
            uint32_t o = r32(vp + 0x44) & 0x1FFFFFFF;
            if (o) { outs[s] = o; break; }
        }
    }
    unsigned int r = f_DoRspCycles(cycles);
    for (uint32_t s = 0; s < data_size; s++) {
        if (outs[s]) add(outs[s], 0x300, 1);
        if (states[s]) add(states[s], STATE_BYTES, 1);
    }
    uint32_t hdr[6] = { 0x4B53544Du, g_tasks, r32(0x110240), data_ptr, data_size, g_nch };
    fwrite(hdr, 4, 6, g_out);
    uint32_t off = 0;
    for (uint32_t i = 0; i < g_nch; i++) {
        fwrite(&g_ch[i], 4, 3, g_out);
        fwrite(g_bytes + off, 1, g_ch[i].len, g_out);
        off += g_ch[i].len;
    }
    g_tasks++;
    return r;
}
