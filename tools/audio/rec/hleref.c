/* tools/audio/rec/hleref.c — offline REFERENCE renderer: replays recorded
 * MusyX tasks (rsprec tasks.bin) through the emulator's HLE RSP plugin
 * (mupen64plus-rsp-hle, GPL) loaded as a black box, optionally with only a
 * subset of voices kept, and writes the blocks it produces. Used to make
 * isolated references (one SFX, the engine voices) for the high-level mixer's
 * validation. No HLE code is copied; the plugin is dlopen'ed and run.
 *
 *   hleref tasks.bin rdram_dump.bin out.wav [first count]
 *     rdram_dump.bin: a raw 8 MB dump from the same session (m64rec M64DUMPS)
 *                     providing the resident audio ucode + OSTask.
 *   env MIX_TBL=0x801af8a0,...  keep only voices whose codebook pointer is listed
 *       MIX_VMASK=0x...          keep only these voice slots
 *       M64REC_RSP=path          HLE plugin (default Homebrew rsp-hle)
 * Unkept voices get zero envelopes (same rule as mixval, voicesel.h).
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define M64P_PLUGIN_PROTOTYPES 1
#include "m64p_types.h"
#include "m64p_plugin.h"
#include "voicesel.h"

static uint8_t *ram, dmem[0x1000], imem[0x1000];
static unsigned regs[32];
static void nop(void) {}
static uint8_t gb(uint32_t a) { return ram[(a & 0x7FFFFF) ^ 3]; }
static void pb(uint32_t a, uint8_t v) { ram[(a & 0x7FFFFF) ^ 3] = v; }
static uint32_t g32(uint32_t a) { return (uint32_t)gb(a) << 24 | (uint32_t)gb(a + 1) << 16 | (uint32_t)gb(a + 2) << 8 | gb(a + 3); }

static void wav_hdr(FILE* f, uint32_t frames, uint32_t rate)
{
    uint32_t data = frames * 4, v; uint16_t h;
    fwrite("RIFF", 1, 4, f); v = 36 + data; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); h = 1; fwrite(&h, 2, 1, f); h = 2; fwrite(&h, 2, 1, f);
    fwrite(&rate, 4, 1, f); v = rate * 4; fwrite(&v, 4, 1, f); h = 4; fwrite(&h, 2, 1, f);
    h = 16; fwrite(&h, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
}

/* byte-level RDRAM view for voicesel (big-endian semantics over host words) */
static uint8_t vs_get(void* c, uint32_t a) { (void)c; return gb(a); }
static void vs_put(void* c, uint32_t a, uint8_t v) { (void)c; pb(a, v); }

int main(int argc, char** argv)
{
    if (argc < 4) { fprintf(stderr, "usage: hleref tasks.bin rdram.bin out.wav [first count]\n"); return 2; }
    long first = argc > 4 ? atol(argv[4]) : 0, count = argc > 5 ? atol(argv[5]) : 1L << 30;
    ram = calloc(1, 0x800000);
    FILE* d = fopen(argv[2], "rb");
    if (!d || fread(ram, 1, 0x800000, d) != 0x800000) { fprintf(stderr, "bad dump\n"); return 2; }
    fclose(d);
    VoiceSel sel; voicesel_init(&sel);

    void* core = dlopen("/opt/homebrew/opt/mupen64plus/lib/libmupen64plus.dylib", RTLD_NOW);
    m64p_error (*cs)(int, const char*, const char*, void*, void (*)(void*, int, const char*), void*, void (*)(void*, m64p_core_param, int)) =
        (void*)dlsym(core, "CoreStartup");
    if (cs(0x020000, "/tmp/m64-audio2/cfg", "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, NULL, NULL, NULL)) { fprintf(stderr, "core\n"); return 2; }
    const char* rp = getenv("M64REC_RSP");
    void* h = dlopen(rp ? rp : "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib", RTLD_NOW);
    if (!h) { fprintf(stderr, "%s\n", dlerror()); return 2; }
    m64p_error (*ps)(m64p_dynlib_handle, void*, void (*)(void*, int, const char*)) = (void*)dlsym(h, "PluginStartup");
    void (*init)(RSP_INFO, unsigned*) = (void*)dlsym(h, "InitiateRSP");
    unsigned (*run)(unsigned) = (void*)dlsym(h, "DoRspCycles");
    if (ps(core, NULL, NULL)) { fprintf(stderr, "plugin startup\n"); return 2; }
    RSP_INFO ri; memset(&ri, 0, sizeof ri);
    ri.RDRAM = ram; ri.DMEM = dmem; ri.IMEM = imem; ri.MI_INTR_REG = &regs[0];
    ri.SP_MEM_ADDR_REG = &regs[1]; ri.SP_DRAM_ADDR_REG = &regs[2]; ri.SP_RD_LEN_REG = &regs[3]; ri.SP_WR_LEN_REG = &regs[4];
    ri.SP_STATUS_REG = &regs[5]; ri.SP_DMA_FULL_REG = &regs[6]; ri.SP_DMA_BUSY_REG = &regs[7]; ri.SP_PC_REG = &regs[8];
    ri.SP_SEMAPHORE_REG = &regs[9]; ri.DPC_START_REG = &regs[10]; ri.DPC_END_REG = &regs[11]; ri.DPC_CURRENT_REG = &regs[12];
    ri.DPC_STATUS_REG = &regs[13]; ri.DPC_CLOCK_REG = &regs[14]; ri.DPC_BUFBUSY_REG = &regs[15]; ri.DPC_PIPEBUSY_REG = &regs[16];
    ri.DPC_TMEM_REG = &regs[17]; ri.CheckInterrupts = nop; ri.ProcessDlistList = nop; ri.ProcessAlistList = nop;
    ri.ProcessRdpList = nop; ri.ShowCFB = nop;
    unsigned cyc = 0;
    init(ri, &cyc);

    uint32_t task_words[16];
    for (int i = 0; i < 16; i++) task_words[i] = g32(0x155248 + 4 * i);

    FILE* f = fopen(argv[1], "rb");
    FILE* o = fopen(argv[3], "wb");
    if (!f || !o) return 2;
    wav_hdr(o, 0, 22047);
    uint32_t frames = 0;
    static uint8_t buf[8 << 20], st_save[0x400];
    int have_state = 0;
    for (;;) {
        uint32_t hd[6];
        if (fread(hd, 4, 6, f) != 6) break;
        long tn = (long)hd[1];
        uint32_t dptr = hd[3], dsz = hd[4], st = 0;
        uint32_t ca[512], cl[512], cp[512], nch = hd[5], off = 0;
        for (uint32_t c = 0; c < nch; c++) {
            uint32_t ch[3];
            if (fread(ch, 4, 3, f) != 3 || fread(buf + off, 1, ch[1], f) != ch[1]) return 2;
            ca[c] = ch[0]; cl[c] = ch[1]; cp[c] = off; off += ch[1];
            if (c < 512 && ch[2] == 1) cl[c] = 0;   /* post chunks are not inputs */
        }
        if (tn >= first + count) break;
        /* the state block is the RSP's own memory: keep ours after the first task */
        if (dsz) st = g32(dptr + 8) & 0x7FFFFF;
        if (have_state && st) for (int i = 0; i < 0x400; i++) st_save[i] = gb(st + i);
        for (uint32_t c = 0; c < nch && c < 512; c++)
            for (uint32_t i = 0; i < cl[c]; i++) pb(ca[c] + i, buf[cp[c] + i]);
        st = dsz ? (g32(dptr + 8) & 0x7FFFFF) : 0;
        if (have_state && st) for (int i = 0; i < 0x400; i++) pb(st + i, st_save[i]);
        for (uint32_t s = 0; s < dsz; s++) voicesel_apply(&sel, dptr + s * 0xA10, vs_get, vs_put, NULL);
        for (int i = 0; i < 16; i++) *(uint32_t*)(dmem + 0xFC0 + 4 * i) = task_words[i];
        *(uint32_t*)(dmem + 0xFF0) = dptr | 0x80000000u;
        *(uint32_t*)(dmem + 0xFF4) = dsz;
        regs[5] = 0;
        run(0xFFFFFFFFu);
        have_state = 1;
        if (tn < first) continue;
        for (uint32_t s = 0; s < dsz; s++) {
            uint32_t vp = dptr + s * 0xA10 + 0x10, outp = 0;
            for (int v = 0; v < 32 && !outp; v++) outp = g32(vp + v * 0x50 + 0x44) & 0x7FFFFF;
            for (int i = 0; i < 384; i++) {
                int16_t q = (int16_t)(gb(outp + 2 * i) << 8 | gb(outp + 2 * i + 1));
                fwrite(&q, 2, 1, o);
            }
            frames += 192;
        }
    }
    fseek(o, 0, SEEK_SET); wav_hdr(o, frames, 22047); fclose(o);
    fprintf(stderr, "hleref: %u frames\n", frames);
    return 0;
}
