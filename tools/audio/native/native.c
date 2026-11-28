/* tools/audio/native/native.c — headless native audio: the decompiled MusyX engine + the
 * high-level mixer from a real RDRAM state, no emulator.
 *
 *   native DUMP FRAMES OUTDIR [ROM]
 *
 * Loads DUMP (8 MB RDRAM, any byte order) into the mirror, then for every VI frame does what
 * the N64 does around the audio thread (game/audio/audio_thread.h):
 *   - AI "buffer done" interrupts at the DAC rate (22047 Hz / 192 frames per buffer, i.e.
 *     1.914 per 60 Hz frame; fractional carry) -> gc_audio_ai_step (AI thread body);
 *   - the scheduler's retrace message -> the sound-command thread (gc_sound_cmd_drain: per-frame
 *     sound update sound_frame_update + queued commands) and gc_audio_post_retrace +
 *     gc_audio_thread_step (audio thread body -> *0x8011EAA8 = snd_audio_frame: sequencer,
 *     voices, SFD build, task post);
 *   - the DMA-list thread for the PI requests the callback queued -> gc_dma_thread_step;
 *   - the RSP stage of every audio task: the scheduler starts it (osSpTaskStartGo of type 2) and its command list
 *     goes to the mixer sink, here task_sink (the SFD capture, then the mixer).
 * Dispatch: production library (hand > merged registry > shims > loud stub) plus, for musyx
 * functions the merge keeps out (UNTESTED), their batch port (tools/audio/native/gen_table.py).
 * Every musyx call is counted; stubs are listed from the production stub sink.
 *
 * Writes OUTDIR/native48.wav (48 kHz sinc, the app path through audio_out), native22.wav
 * (N64 rate, cubic: the subframe-check mode), sfd.bin (every SFD block the engine built:
 * u32 LE task number, u32 LE sfd index, u32 LE physical address, 0xA10 bytes N64 order, then u32 LE
 * count + {u32 addr, u32 len, bytes} of every sample-cache piece / codebook a voice references), calls.tsv (musyx calls).
 */
#include "pp_rt.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("pp_mem.h")
#include "pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif
#include "../../../game/audio/audio_thread.h"
#include "../../../game/audio/audio_out.h"
#include "../../../game/audio/mixer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../sfd_ram.h"
#include "native/service_queues.h"   /* hw (the hardware layer: its OSTask words), the mixer sink of the platform */

extern long port_calls[];
extern const int port_n;
extern const char *const port_name[];
extern const unsigned port_addr[];
extern const int port_prod[];
const PPPortInfo *const *port_table(void);

static FILE *g_sfd, *g_w22;
static GcMixer g_m22;
static u32 g_task;
static long g_n22;
static float g_buf[8192 * 2];
static int g_dbg, g_frame, g_phase;

static void wav_hdr(FILE *f, int rate, long frames)
{
    u32 d = (u32)frames * 4, v;
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f); v = 36 + d; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f);
    { u16 x[2] = {1, 2}; fwrite(x, 2, 2, f); }
    v = (u32)rate; fwrite(&v, 4, 1, f); v = (u32)rate * 4; fwrite(&v, 4, 1, f);
    { u16 x[2] = {4, 16}; fwrite(x, 2, 2, f); }
    fwrite("data", 1, 4, f); fwrite(&d, 4, 1, f);
}

static void wav_put(FILE *f, const float *s, int frames)
{
    for (int i = 0; i < frames * 2; i++) {
        float x = s[i] * 32768.0f;
        s16 v = x > 32767.f ? 32767 : x < -32768.f ? -32768 : (s16)(x < 0 ? x - 0.5f : x + 0.5f);
        fwrite(&v, 2, 1, f);
    }
}

static u32 rd32(u32 a) { const u8 *b = gc_rdram + (a & 0x7FFFFF); return (u32)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3]; }
static u32 rd16(u32 a) { const u8 *b = gc_rdram + (a & 0x7FFFFF); return (u32)b[0] << 8 | b[1]; }
/* the RDRAM bytes each voice references besides its record (catsrc pieces, codebook 0x100
 * bytes): the sample-cache lines the engine streamed, compared by compare_sfd.py */
static void voice_chunks(u32 sfd)
{
    u32 n = rd16(sfd), a[32 * 5], l[32 * 5], k = 0;
    for (u32 v = 0; v < n && v < 32; v++) {
        u32 o = sfd + 0x10 + 0x50 * v;
        for (int c = 0; c < 2; c++) {
            u32 q = o + 0x24 + 12 * c;
            if (rd32(q) && rd16(q + 8)) { a[k] = rd32(q) & 0x1FFFFFFF; l[k++] = rd16(q + 8); }
            if (rd32(q + 4) && rd16(q + 10)) { a[k] = rd32(q + 4) & 0x1FFFFFFF; l[k++] = rd16(q + 10); }
        }
        if (rd32(o + 0x40)) { a[k] = rd32(o + 0x40) & 0x1FFFFFFF; l[k++] = 0x100; }
    }
    fwrite(&k, 4, 1, g_sfd);
    for (u32 i = 0; i < k; i++) {
        fwrite(&a[i], 4, 1, g_sfd); fwrite(&l[i], 4, 1, g_sfd);
        fwrite(gc_rdram + (a[i] & 0x7FFFFF), 1, l[i], g_sfd);
    }
}

static void hook(u32 data, u32 nsfd)
{
    if (g_dbg)
        fprintf(stderr, "task %u: frame %d phase %d data 0x%08X nsfd %u cursor %u play %u\n", g_task, g_frame, g_phase,
                data, nsfd, pp_ld_u16(0x80038360u), pp_ld_u8(0x80038288u));
    for (u32 s = 0; s < nsfd; s++) {
        u32 a = (data & 0x1FFFFFFFu) + s * 0xA10u;
        fwrite(&g_task, 4, 1, g_sfd); fwrite(&s, 4, 1, g_sfd); fwrite(&a, 4, 1, g_sfd);
        fwrite(gc_rdram + a, 1, 0xA10, g_sfd);
        voice_chunks(a);
    }
    int n = sfd_ram_render_task(&g_m22, gc_rdram, data & 0x1FFFFFFFu, nsfd, g_buf, 8192);
    wav_put(g_w22, g_buf, n);
    g_n22 += n;
    g_task++;
}

/* the platform's mixer sink: every audio task the scheduler runs (its OSTask words are the hardware layer's, hw.task_*), captured, then
 * mixed as audio_out's own sink does */
static void task_sink(const AudioTask *task, void *ud)
{
    (void)ud;
    hook(hw.task_data_ptr, task->blocks);
    gc_audio_submit_task(task->commands, task->blocks);
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: native DUMP FRAMES OUTDIR [ROM]\n"); return 2; }
    const char *rom = argc > 4 ? argv[4] : "/Users/joshuagross/Source/rush-2149-rebuild/San Francisco Rush 2049 (USA).z64";
    int frames = atoi(argv[2]);
    char p[1024];
    if (gc_rdram_load_dump(argv[1]) < 0) return 1;
    /* cartridge reads: the ROM image at offset 0. MusyX streams its samples with KSEG1
     * addresses (devAddr 0xB0xxxxxx); the osPiStartDma shim reads ROM offset devAddr & 0x0FFFFFFF
     * as the PI manager does, so no extra mapping is needed any more. */
    if (gc_rom_load(rom) != 0) fprintf(stderr, "native: no ROM image (%s): PI DMA from extracted files only\n", rom);
    pp_rt_init();
    {   /* musyx batch ports the production dispatch lacks (and a counter on every musyx call) */
        const PPPortInfo *const *t = port_table();
        int added = 0, wrapped = 0;
        for (int i = 0; t[i]; i++) {
            if (pp_lookup_hand(t[i]->addr)) continue;      /* a hand port wins, as in production */
            if (!port_prod[i]) added++; else wrapped++;
            pp_hand_add(t[i]);
        }
        fprintf(stderr, "native: %d musyx batch ports added (not in production), %d production ports counted\n", added, wrapped);
    }
    snprintf(p, sizeof p, "%s/sfd.bin", argv[3]); g_sfd = fopen(p, "wb");
    snprintf(p, sizeof p, "%s/native22.wav", argv[3]); g_w22 = fopen(p, "wb");
    snprintf(p, sizeof p, "%s/native48.wav", argv[3]);
    FILE *w48 = fopen(p, "wb");
    if (!g_sfd || !g_w22 || !w48) { perror("native: output"); return 1; }
    wav_hdr(g_w22, 22047, 0); wav_hdr(w48, 48000, 0);
    gc_mixer_init(&g_m22, 0.0, GC_MIX_INTERP_CUBIC);
    gc_audio_init(48000.0, GC_MIX_INTERP_SINC);
    audio_set_sink(task_sink, NULL);
    pp_stub_frame_mark();
    gc_audio_vi_reset();
    gc_sound_cmd_attach();   /* the sound-command thread runs as its priority makes it (sec. 12) */
    g_dbg = getenv("NATIVE_DEBUG") != NULL;

    const double ai_per_frame = 22047.0 / 192.0 / 60.0;
    double ai_acc = 0;
    long n48 = 0, ai_events = 0, tasks = 0;
    /* replay mode (NATIVE_AISCHED=file of per-task SFD counts, compare_sfd.py --sched): the AI
     * interrupts are posted so that every callback builds as many subframes as the emulator's
     * task did, i.e. the recording's interrupt timing instead of the nominal DAC rate */
    static int want[1 << 16];
    int nwant = 0;
    if (getenv("NATIVE_AISCHED")) {
        FILE *sf = fopen(getenv("NATIVE_AISCHED"), "r");
        if (!sf) { perror("NATIVE_AISCHED"); return 1; }
        while (nwant < (1 << 16) && fscanf(sf, "%d", &want[nwant]) == 1) nwant++;
        fclose(sf);
    }
    /* messages the dump caught pending (a retrace the audio thread had not taken yet, a task
     * the scheduler had not run) are handled before the first new retrace */
    g_frame = -1;
    while (gc_audio_thread_step() >= 0)
        gc_dma_thread_step();
    gc_dma_thread_step();
    tasks = (long)g_task;
    for (int f = 0; f < frames; f++) {
        if (nwant) {
            if ((u32)tasks >= (u32)nwant) break;
            for (int k = 0; k < 16; k++) {
                u32 nb = pp_ld_u16(0x80038292u), play = pp_ld_u8(0x80038288u), cur = pp_ld_u16(0x80038360u);
                u32 target = play == 0 ? nb - 1 : play - 1;
                u32 pend = (target + nb - cur) % nb;
                if ((s32)pend >= want[tasks]) break;
                gc_audio_ai_step();
                ai_events++;
            }
        } else {
            /* the app path: one call per VI frame (audio_thread.h) */
            g_frame = f;
            tasks += gc_audio_vi_tick();
            for (ai_acc += ai_per_frame; ai_acc >= 1.0; ai_acc -= 1.0)
                ai_events++;
            goto drain;
        }
        g_frame = f; g_phase = 0;
        g_phase = 1;
        gc_sound_cmd_post_retrace();
        gc_audio_post_retrace();
        gc_sound_cmd_drain();
        while (gc_audio_thread_step() >= 0)
            ;
        gc_dma_thread_step();      /* PI completions of the requests the callback queued */
        g_phase = 2;
        tasks = (long)g_task;
    drain:;
        int got;
        while ((got = gc_audio_render(g_buf, 4096)) > 0) {
            wav_put(w48, g_buf, got);
            n48 += got;
            if (got < 4096) break;
        }
    }
    wav_hdr(w48, 48000, n48); fclose(w48);
    wav_hdr(g_w22, 22047, g_n22); fclose(g_w22);
    fclose(g_sfd);
    fprintf(stderr, "native: %d frames, %ld AI events, %ld audio tasks, %u SFD tasks hooked, %ld frames @48k, %ld @22047\n",
            frames, ai_events, tasks, g_task, n48, g_n22);
    snprintf(p, sizeof p, "%s/calls.tsv", argv[3]);
    FILE *c = fopen(p, "w");
    fprintf(c, "name\taddr\tin_production\tcalls\n");
    long untested_calls = 0; int untested_fns = 0, fns = 0;
    for (int i = 0; i < port_n; i++)
        if (port_calls[i]) {
            fprintf(c, "%s\t0x%08X\t%d\t%ld\n", port_name[i], port_addr[i], port_prod[i], port_calls[i]);
            fns++;
            if (!port_prod[i]) { untested_fns++; untested_calls += port_calls[i]; }
        }
    fclose(c);
    fprintf(stderr, "native: %d musyx functions executed, %d of them outside production (%ld calls)\n", fns, untested_fns, untested_calls);
    {
        u32 a[256]; long n[256]; const char *l[256];
        int k = pp_stub_frame_stats(a, n, l, 256);
        fprintf(stderr, "native: %d distinct stubs hit\n", k);
        for (int i = 0; i < k; i++) fprintf(stderr, "  STUB 0x%08X %-28s %ld\n", a[i], l[i] ? l[i] : "?", n[i]);
    }
    return 0;
}
