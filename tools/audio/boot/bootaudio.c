/* tools/audio/boot/bootaudio.c — the decompiled boot (game/boot, references/boot-and-threads.md) with the audio
 * path heard: every audio RSP task the game's own scheduler starts goes through the high-level
 * mixer (the scheduler's RSP start -> the platform sink -> gc_audio_submit_task), the AI buffers the AI thread queues
 * are logged, and the 48 kHz output is written as a WAV.
 *
 * usage: bootaudio --resources DIR [--fields N] [--script FILE] [--wav OUT.wav] [--dump OUT.bin]
 *                  [--watch] [--count ADDR]..  (watch: audio globals every 60 fields; count: calls of a
 *                  main-image port). Scripts: tools/playable/scripts format (FIELD BUTTONS [X Y] [HOLD]).
 * Output lines: AUDIO (per 300 fields: audio tasks, SFD frames, AI buffers), SUMMARY.
 * Exit 0 unless the machine died. */
#include "boot.h"
#include "audio/audio_thread.h"
#include "audio/audio_out.h"
#include "native/nat_platform.h"   /* the mixer sink of the platform */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("runtime/pp_mem.h")
#include "runtime/pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif

typedef struct { u32 field; u16 buttons; s8 x, y; u32 hold; } Step;   /* tools/playable script lines */
static Step g_steps[1024];
static int g_nsteps, g_watch;
static u32 g_fields = 900, g_aud_tasks, g_aud_frames, g_ai_bufs;
static FILE *g_wav;
static void poll_stubs(void);
static long g_wav_frames;
static const char *g_dump;

static void wav_hdr(FILE *f, long frames)
{
    u32 bytes = (u32)(frames * 2 * 2);
    u8 h[44];
    memcpy(h, "RIFF", 4); u32 v = 36 + bytes; memcpy(h + 4, &v, 4); memcpy(h + 8, "WAVEfmt ", 8);
    v = 16; memcpy(h + 16, &v, 4); u16 s = 1; memcpy(h + 20, &s, 2); s = 2; memcpy(h + 22, &s, 2);
    v = 48000; memcpy(h + 24, &v, 4); v = 48000 * 4; memcpy(h + 28, &v, 4); s = 4; memcpy(h + 32, &s, 2);
    s = 16; memcpy(h + 34, &s, 2); memcpy(h + 36, "data", 4); memcpy(h + 40, &bytes, 4);
    fseek(f, 0, SEEK_SET); fwrite(h, 1, 44, f);
}
static void drain(void)
{
    float buf[2 * 1024];
    int n;
    while ((n = gc_audio_render(buf, 1024)) > 0) {
        if (g_wav) {
            for (int i = 0; i < 2 * n; i++) {
                float x = buf[i] * 32767.0f; s16 q = (s16)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
                fwrite(&q, 2, 1, g_wav);
            }
            g_wav_frames += n;
        }
        if (n < 1024) break;
    }
}
/* --count ADDR: count the calls of a main-image function (wraps its dispatch entry) */
static u32 g_cnt_addr[16]; static long g_cnt[16]; static int g_ncnt, g_wrapped;
static PPPortInfo g_wrap[16];
static const PPPortInfo *g_tab[4096];
#define WRAP(k) static PPRet w##k(const PPArg *a) { g_cnt[k]++; \
    if (getenv("BOOTAUDIO_ARGS")) printf("CALL field=%u 0x%08X args 0x%08X 0x%08X 0x%08X 0x%08X\n", boot_os_field(), g_cnt_addr[k], a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); const PPPortInfo *p = pp_lookup_generated(g_cnt_addr[k]); \
    PPRet r; memset(&r, 0, sizeof r); return p ? pp_run_port(p, a) : pp_unported_call(g_cnt_addr[k], "", "count", 0, a); }
WRAP(0) WRAP(1) WRAP(2) WRAP(3) WRAP(4) WRAP(5) WRAP(6) WRAP(7)
static pp_thunk g_wfn[8] = { w0, w1, w2, w3, w4, w5, w6, w7 };
static void wrap_install(void)
{
    int n = 0;
    if (g_wrapped || !g_ncnt) return;
    g_wrapped = 1;
    for (int k = 0; k < g_ncnt && k < 8; k++) {
        const PPPortInfo *p = pp_lookup_generated(g_cnt_addr[k]);
        if (!p) continue;
        g_wrap[k] = *p; g_wrap[k].fn = g_wfn[k];
        g_tab[n++] = &g_wrap[k];
    }
    for (int i = 0; pp_hand_table && pp_hand_table[i] && n < 4095; i++) g_tab[n++] = pp_hand_table[i];
    g_tab[n] = NULL;
    pp_hand_table = g_tab;
}
static int on_retrace(void *user, u32 field)
{
    (void)user;
    wrap_install();
    poll_stubs();
    if (g_ncnt && field % 60 == 0) {
        printf("COUNT field=%u", field);
        for (int k = 0; k < g_ncnt; k++) printf(" %08X=%ld", g_cnt_addr[k], g_cnt[k]);
        printf("\n");
    }
    if (field % 300 == 0)
        printf("AUDIO field=%u tasks=%u frames=%u ai_bufs=%u song=%d cb=%08X\n", field, g_aud_tasks, g_aud_frames,
               g_ai_bufs, (s32)pp_ld_u32(0x80110240u), pp_ld_u32(0x8011EAA8u));
    if (g_watch && field % 60 == 0)
        printf("WATCH field=%u cb=%08X cursor=%04X clock=%08X engine=%u nbuf=%u play=%u song=%d cmdq=%d lock=%d\n", field,
               pp_ld_u32(0x8011EAA8u), pp_ld_u16(0x80038360u), pp_ld_u32(0x80152748u), pp_ld_u8(0x8002C630u),
               pp_ld_u16(0x80038292u), pp_ld_u8(0x80038288u), (s32)pp_ld_u32(0x80110240u), pp_ld_s32(0x801427B0u),
               pp_ld_s32(0x80142730u));
    if (g_watch && field % 60 == 0)
        printf("WATCH field=%u blk=%08X %08X %08X %08X freehead=%08X\n", field, pp_ld_u32(0x80142DD8u), pp_ld_u32(0x80142DDCu),
               pp_ld_u32(0x80142DE0u), pp_ld_u32(0x80142DE4u), pp_ld_u32(0x80142770u));
    drain();
    return field >= g_fields;
}
static void on_pad(void *user, int ch, u16 *b, s8 *x, s8 *y, int *present)
{
    (void)user;
    *present = 1;
    if (ch != 0) return;
    u32 f = boot_os_field();
    for (int i = 0; i < g_nsteps && g_steps[i].field <= f; i++) {
        int up = g_steps[i].hold && f >= g_steps[i].field + g_steps[i].hold;
        *b = up ? 0 : g_steps[i].buttons; *x = g_steps[i].x; *y = g_steps[i].y;
    }
}
/* an audio task never reaches the sp_task hook: the scheduler's RSP start (osSpTaskStartGo of type 2) hands its command list to the platform's
 * mixer sink, this one (counted, then mixed as audio_out's own sink does) */
static void on_sp(void *user, const struct OSScTask *task, u32 type) { (void)user; (void)task; (void)type; }
static void on_audio_task(const AudioTask *task, void *ud)
{
    (void)ud;
    int n = gc_audio_submit_task(task->commands, task->blocks);
    g_aud_tasks++;
    if (n > 0) g_aud_frames += (u32)n;
}
static void on_ai(void *user, const void *buffer, u32 len) { (void)user; (void)buffer; (void)len; g_ai_bufs++; }
static int g_nst;
static void poll_stubs(void)
{
    u32 addr[1024]; long cnt[1024]; const char *lab[1024];
    int n = pp_stub_stats(addr, cnt, lab, 1024);
    for (int i = g_nst; i < n && i < 1024; i++)
        printf("STUB field=%u thread=%s addr=0x%08X label=%s state=0x%08X\n", boot_os_field(), boot_os_current_name(), addr[i],
               lab[i] ? lab[i] : "?", pp_ld_u32(0x801174B4u));
    if (n > g_nst) g_nst = n;
}
static void dump_and_exit(int code)
{
    poll_stubs();
    drain();
    if (g_wav) { wav_hdr(g_wav, g_wav_frames); fclose(g_wav); }
    if (g_dump) { FILE *f = fopen(g_dump, "wb"); if (f) { fwrite(gc_rdram, 1, GC_RDRAM_SIZE, f); fclose(f); } }
    printf("SUMMARY fields=%u frames=%u audio_tasks=%u (boot_stats %u) sfd_frames=%u ai_bufs=%u wav_frames=%ld threads=%d state=0x%08X\n",
           boot_os_field(), pp_ld_u32(0x80142AFCu), g_aud_tasks, boot_stats.audio_tasks, g_aud_frames, g_ai_bufs,
           g_wav_frames, boot_os_thread_count(), pp_ld_u32(0x801174B4u));
    fflush(stdout);
    _exit(code);
}
static void on_abort(int sig)
{
    (void)sig;
    printf("DIED field=%u thread=%s\n", boot_os_field(), boot_os_current_name());
    boot_os_dump(stdout);
    dump_and_exit(3);
}

int main(int argc, char **argv)
{
    BootConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.resources = getenv("RUSH_RESOURCES");
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--resources") && i + 1 < argc) cfg.resources = argv[++i];
        else if (!strcmp(argv[i], "--fields") && i + 1 < argc) g_fields = (u32)strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc) { g_wav = fopen(argv[++i], "wb"); if (g_wav) wav_hdr(g_wav, 0); }
        else if (!strcmp(argv[i], "--dump") && i + 1 < argc) g_dump = argv[++i];
        else if (!strcmp(argv[i], "--watch")) g_watch = 1;
        else if (!strcmp(argv[i], "--count") && i + 1 < argc && g_ncnt < 8) g_cnt_addr[g_ncnt++] = (u32)strtoul(argv[++i], 0, 16);
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) {
            FILE *f = fopen(argv[++i], "r"); char l[256];
            while (f && fgets(l, sizeof l, f) && g_nsteps < 1024) {
                char *h = strchr(l, '#'); if (h) *h = 0;
                unsigned fl, bt, hold = 0; int x = 0, y = 0;
                int k = sscanf(l, "%u %x %d %d %u", &fl, &bt, &x, &y, &hold);
                if (k >= 2) g_steps[g_nsteps++] = (Step){ fl, (u16)bt, (s8)x, (s8)y, k >= 5 ? hold : 0 };
            }
            if (f) fclose(f);
        } else { fprintf(stderr, "bootaudio: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!cfg.resources) { fprintf(stderr, "bootaudio: --resources DIR required\n"); return 2; }
    gc_audio_init(48000.0, 1);
    nat_audio_set_sink(on_audio_task, NULL);
    cfg.hooks.retrace = on_retrace;
    cfg.hooks.pad = on_pad;
    cfg.hooks.sp_task = on_sp;
    cfg.hooks.audio = on_ai;
    signal(SIGABRT, on_abort);
    if (boot_run(&cfg) != 0) { fprintf(stderr, "bootaudio: boot failed\n"); return 1; }
    dump_and_exit(0);
}
