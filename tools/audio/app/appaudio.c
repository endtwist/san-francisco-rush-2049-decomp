/* tools/audio/app/appaudio.c — the app's race path headless (Rush2049-Mac gcb.c, unchanged),
 * for the audio lane (docs/063 sec. 12).
 *
 *   appaudio RESOURCES SNAP.gz TICKS [WAV]
 *
 * gcb_resources_init(RESOURCES) (cartridge reads), gcb_load_snapshot(SNAP), then TICKS x
 * gcb_step(INPUT|RACE|AI) with the pad holding A (gas) from tick 30. Every tick the audio
 * side (gc_audio_vi_tick sequence) runs inside gcb_step. Reports the fault guard's count and
 * last message, audio tasks, and (WAV) the 48 kHz output the app would play.
 * GCB_SOUND_STUBS_OFF=1 (gcb's own dev switch) runs the four production sound ports instead of
 * gcb's STUBs; APPAUDIO_GAS=0 holds no button.
 * APPAUDIO_NEW=1: the change proposed to the app lane (docs/063 sec. 12.3), applied from
 * outside gcb: gcb's own audio drive off (gcb_audio_drive(0)); after the load
 * gc_audio_vi_reset() + the pending-message resume, gc_sound_cmd_attach(); per tick
 * gc_audio_vi_tick() right before gcb_step (gcb counts the VI field first, one call earlier
 * here: nothing on the audio side reads that counter). */
#include "gcb.h"
#include "audio/audio_thread.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static long g_sfds, g_voices;
static FILE *g_vt;   /* APPAUDIO_VTRACE=file: per SFD, per voice: codebook, pitch step (+0x22), left gain */
static uint32_t g_cb[512]; static long g_cbn[512]; static int g_ncb;
static void vhook(u32 data, u32 nsfd)   /* voices per SFD block (u16 count at +0) */
{
    for (u32 i = 0; i < nsfd; i++) {
        u32 sfd = data + i * 0xA10u; int n = gcb_rs16(sfd) & 0xFFFF;
        g_sfds++; g_voices += n;
        for (int v = 0; v < n && v < 32; v++) {   /* codebook pointer +0x40 of each voice record */
            u32 cb = gcb_ru32(sfd + 0x10 + 0x50 * v + 0x40);
            int k; for (k = 0; k < g_ncb && g_cb[k] != cb; k++) ;
            if (k == g_ncb && g_ncb < 512) g_cb[g_ncb++] = cb;
            if (k < 512) g_cbn[k]++;
            if (g_vt) fprintf(g_vt, "%ld %d 0x%08X %u %u\n", g_sfds, v, cb, gcb_ru32(sfd + 0x10 + 0x50 * v + 0x20) & 0xFFFF, (unsigned)(gcb_ru32(sfd + 0x10 + 0x50 * v) >> 16));
        }
    }
}
static void wav_hdr(FILE *f, unsigned frames)
{
    unsigned data = frames * 4, v;
    fwrite("RIFF", 1, 4, f); v = 36 + data; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    unsigned short s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    v = 48000; fwrite(&v, 4, 1, f); v = 48000 * 4; fwrite(&v, 4, 1, f);
    s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "usage: appaudio RESOURCES SNAP.gz TICKS [WAV]\n"); return 2; }
    int n = gcb_resources_init(argv[1]);
    gcb_audio_init(48000.0, 1);
    const char *nw = getenv("APPAUDIO_NEW");
    int lane_new = nw && nw[0] == '1';
    if (lane_new) gcb_audio_drive(0);
    long r;
    if (strstr(argv[2], ".xor.gz")) {   /* car variants: XOR images over snap_t1_car00.gz in the same folder */
        char base[1024]; snprintf(base, sizeof base, "%s", argv[2]);
        char *sl = strrchr(base, '/'); snprintf(sl ? sl + 1 : base, sizeof base - (size_t)(sl ? sl + 1 - base : 0), "snap_t1_car00.gz");
        r = gcb_load_snapshot_xor(base, argv[2]);
    } else r = gcb_load_snapshot(argv[2]);
    if (r <= 0) { fprintf(stderr, "snapshot load failed\n"); return 1; }
    if (lane_new) {
        gc_audio_vi_reset();
        gc_audio_task_hook = vhook;
        if (getenv("APPAUDIO_VTRACE")) g_vt = fopen(getenv("APPAUDIO_VTRACE"), "w");
        gc_sound_cmd_attach();
        while (gc_audio_thread_step() >= 0) { gc_dma_thread_step(); gc_audio_sched_audio_tasks(); }
        gc_dma_thread_step();
        gc_audio_sched_audio_tasks();
    }
    long ntask = 0;
    int trace = getenv("APPAUDIO_TRACE") != NULL;
    long ticks = atol(argv[3]);
    FILE *w = argc > 4 ? fopen(argv[4], "wb") : NULL;
    if (w) wav_hdr(w, 0);
    const char *g = getenv("APPAUDIO_GAS");
    int gas = !(g && g[0] == '0');
    static float buf[2 * 4096];
    unsigned frames = 0; double peak = 0; long clip = 0;
    long f0 = gcb_fault_count();
    for (long t = 0; t < ticks; t++) {
        gcb_set_pad(0, (gas && t >= 30) ? 0x8000 : 0, 0, 0);
        if (lane_new) ntask += gc_audio_vi_tick();
        if (trace) { int u = 0; for (int i = 0; i < 128; i++) u += gcb_ru8(0x80142DD8u + i * 24 + 3) != 0;
            fprintf(stderr, "TRACE tick %ld pool_used %d cmdq %u lock %u cmds %ld\n", t, u, gcb_ru32(0x801427A8u + 8), gcb_ru32(0x80142728u + 8), gc_sound_cmd_count()); }
        gcb_step(GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI);
        int k;
        while ((k = gcb_audio_buffered()) > 0) {
            if (k > 4096) k = 4096;
            int got = gcb_audio_render(buf, k);
            for (int i = 0; i < 2 * got; i++) {
                float v = buf[i]; double a = fabs(v);
                if (a > peak) peak = a;
                if (a > 1.0) clip++;
                if (w) { float c = v > 1 ? 1 : (v < -1 ? -1 : v); short s = (short)lrintf(c * 32767.0f); fwrite(&s, 2, 1, w); }
            }
            frames += got;
            if (got < k) break;
        }
    }
    if (w) { fseek(w, 0, SEEK_SET); wav_hdr(w, frames); fclose(w); }
    printf("APPAUDIO snap=%s mapped=%d ticks=%ld faults=%ld audio_faults=%ld audio_tasks=%ld sound_cmds=%ld voices_per_sfd=%.2f frames=%u peak=%.3f clipped=%ld last_fault=\"%s\"\n",
           argv[2], n, ticks, gcb_fault_count() - f0, gcb_audio_faults(), lane_new ? ntask : gcb_audio_tasks(), gc_sound_cmd_count(), g_sfds ? (double)g_voices / g_sfds : 0.0, frames, peak, clip, gcb_last_fault());
    if (getenv("APPAUDIO_CB"))   /* voice-subframes per codebook (sample identity, tools/audio/rec/whichsample.py) */
        for (int k = 0; k < g_ncb; k++) printf("CB 0x%08X %ld\n", g_cb[k], g_cbn[k]);
    return 0;
}
