/* tools/playable/run.c — headless playable runner (docs/072).
 *
 * Boots the decompiled game from its own spine (gamecore/boot: power-on ->
 * boot thread -> idle / main / scheduler / loader / sim / game threads ->
 * game_loop 0x800FD464) with scripted controller input, and records every
 * stub the game reaches in reach order (field = VI retrace since power-on,
 * N64 thread, game state 0x801174B4 at the time).
 *
 * usage: run [--resources DIR] [--fields N] [--script FILE] [--name NAME]
 *            [--report FILE] [--trace] [--verbose] [--stop-at-stub] [--dump-on-die FILE]
 * script lines (later lines win from their field on; '#' comments):
 *   FIELD BUTTONS_HEX [STICK_X STICK_Y] [HOLD] [PAD]   pad PAD (0..3, default 0 = pad 1) from FIELD on
 *        (HOLD = number of fields the buttons stay down, then released;
 *         default: until the next line)
 * Output: one line per new stub ("STUB field=... addr=... label=..."), a
 * state line whenever 0x801174B4 changes, and a summary
 * ("frames before first stub", swaps, tasks). Exit 0 unless the machine died. */
#include "boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <signal.h>

typedef struct { u32 field; u16 buttons; s8 x, y; u32 hold; int pad; } Step;
static Step g_steps[4096];
static int g_nsteps;
static u32 g_fields = 600, g_first_stub_field = 0xFFFFFFFFu;
static int g_nstubs_seen, g_trace, g_stop_at_stub;
static u32 g_last_state = 0xFFFFFFFFu, g_last_prev = 0xFFFFFFFFu;
static FILE *g_rep;
static const char *g_name = "boot";
static u32 g_gfx_seen;
static u32 g_other[256]; static int g_nother;
static const char *g_dump_on_die;   /* --dump-on-die FILE: the 8 MB mirror at the fault (big-endian) */
static u32 g_first_own_field = 0xFFFFFFFFu, g_first_own_addr, g_frames_at_own;

static int is_other(u32 a) { for (int i = 0; i < g_nother; i++) if (g_other[i] == a) return 1; return 0; }
static void load_other(const char *p)
{
    FILE *f = fopen(p, "r"); char l[256];
    if (!f) return;
    while (fgets(l, sizeof l, f)) { unsigned a; if (l[0] != '#' && sscanf(l, "%x", &a) == 1 && g_nother < 256) g_other[g_nother++] = a; }
    fclose(f);
}

static void out(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void out(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt); vprintf(fmt, ap); va_end(ap);
    if (g_rep) { va_start(ap, fmt); vfprintf(g_rep, fmt, ap); va_end(ap); }
    fflush(stdout);
}

static void poll_stubs(u32 field)
{
    u32 addr[4096]; long cnt[4096]; const char *lab[4096];
    int n = pp_stub_stats(addr, cnt, lab, 4096);
    for (int i = g_nstubs_seen; i < n && i < 4096; i++) {
        if (g_first_stub_field == 0xFFFFFFFFu) g_first_stub_field = field;
        int other = is_other(addr[i]);
        if (!other && g_first_own_field == 0xFFFFFFFFu) { g_first_own_field = field; g_first_own_addr = addr[i]; g_frames_at_own = pp_ld_u32(0x80142AFCu); }
        out("STUB %s field=%u frames=%u addr=0x%08X label=%s state=0x%08X%s\n", g_name, field, pp_ld_u32(0x80142AFCu), addr[i],
            lab[i] ? lab[i] : "?", pp_ld_u32(0x801174B4u), other ? " (other lane)" : "");
    }
    if (n > g_nstubs_seen) g_nstubs_seen = n;
}

static int on_retrace(void *user, u32 field)
{
    (void)user;
    poll_stubs(field);
    u32 st = pp_ld_u32(0x801174B4u), pv = pp_ld_u32(0x801174B8u);
    if (st != g_last_state || pv != g_last_prev) {
        out("STATE %s field=%u state=0x%08X prev=0x%08X frames=%u swaps=%u gfx=%u\n", g_name, field, st, pv,
            pp_ld_u32(0x80142AFCu), boot_stats.swaps, boot_stats.gfx_tasks);
        g_last_state = st; g_last_prev = pv;
    }
    if (g_trace && field % 60 == 0)
        out("TICK %s field=%u frames=%u swaps=%u gfx=%u audio=%u si=%u res=%u\n", g_name, field,
            pp_ld_u32(0x80142AFCu), boot_stats.swaps, boot_stats.gfx_tasks, boot_stats.audio_tasks,
            boot_stats.si_reads, boot_stats.res_loads);
    if (g_stop_at_stub && g_first_own_field != 0xFFFFFFFFu) return 1;
    return field >= g_fields;
}

/* gc_fatal / pp_fault abort: report where the machine died, with the stubs so far */
static void on_abort(int sig)
{
    (void)sig;
    poll_stubs(boot_os_field());
    out("PLAYABLE %s first_own_stub_field=%d first_own_stub=0x%08X frames_before=%u\n", g_name,
        g_first_own_field == 0xFFFFFFFFu ? -1 : (int)g_first_own_field, g_first_own_addr,
        g_first_own_field == 0xFFFFFFFFu ? pp_ld_u32(0x80142AFCu) : g_frames_at_own);
    out("DIED %s field=%u thread=%s frames=%u state=0x%08X\n", g_name, boot_os_field(), boot_os_current_name(),
        pp_ld_u32(0x80142AFCu), pp_ld_u32(0x801174B4u));
    boot_os_dump(stdout);
    if (g_dump_on_die) { FILE *d = fopen(g_dump_on_die, "wb"); if (d) { fwrite(gc_rdram, 1, GC_RDRAM_SIZE, d); fclose(d); } }
    if (g_rep) fclose(g_rep);
    fflush(stdout);
    _exit(3);
}

static void on_pad(void *user, int ch, u16 *b, s8 *x, s8 *y, int *present)
{
    (void)user;
    *present = 1;   /* four controllers, as in every emulator capture (bitpattern 0x0F) */
    u32 f = boot_os_field();
    for (int i = 0; i < g_nsteps; i++) {
        if (g_steps[i].field > f) break;
        if (g_steps[i].pad != ch) continue;
        if (g_steps[i].hold && f >= g_steps[i].field + g_steps[i].hold) { *b = 0; *x = g_steps[i].x; *y = g_steps[i].y; }
        else { *b = g_steps[i].buttons; *x = g_steps[i].x; *y = g_steps[i].y; }
    }
}

static void on_sp(void *user, u32 task, u32 type) { (void)user; (void)task; if (type == 1) g_gfx_seen++; }

static void load_script(const char *p)
{
    FILE *f = fopen(p, "r");
    if (!f) { fprintf(stderr, "run: cannot open script %s\n", p); exit(2); }
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *h = strchr(line, '#'); if (h) *h = 0;
        unsigned fl, bt; int x = 0, y = 0; unsigned hold = 0; int pad = 0;
        int k = sscanf(line, "%u %x %d %d %u %d", &fl, &bt, &x, &y, &hold, &pad);
        if (k < 2) continue;
        if (g_nsteps >= 4096) break;
        g_steps[g_nsteps++] = (Step){ fl, (u16)bt, (s8)x, (s8)y, k >= 5 ? hold : 0, k >= 6 ? (pad & 3) : 0 };
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    BootConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.resources = getenv("RUSH_RESOURCES");
    const char *report = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--resources") && i + 1 < argc) cfg.resources = argv[++i];
        else if (!strcmp(argv[i], "--fields") && i + 1 < argc) g_fields = (u32)strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) load_script(argv[++i]);
        else if (!strcmp(argv[i], "--name") && i + 1 < argc) g_name = argv[++i];
        else if (!strcmp(argv[i], "--report") && i + 1 < argc) report = argv[++i];
        else if (!strcmp(argv[i], "--trace")) g_trace = 1;
        else if (!strcmp(argv[i], "--verbose")) cfg.verbose = 1;
        else if (!strcmp(argv[i], "--stop-at-stub")) g_stop_at_stub = 1;
        else if (!strcmp(argv[i], "--dump-on-die") && i + 1 < argc) g_dump_on_die = argv[++i];
        else if (!strcmp(argv[i], "--other") && i + 1 < argc) load_other(argv[++i]);
        else { fprintf(stderr, "run: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!cfg.resources) { fprintf(stderr, "run: --resources DIR (or $RUSH_RESOURCES) required\n"); return 2; }
    if (report) g_rep = fopen(report, "w");
    cfg.hooks.retrace = on_retrace;
    cfg.hooks.pad = on_pad;
    cfg.hooks.sp_task = on_sp;
    signal(SIGABRT, on_abort);
    int rc = boot_run(&cfg);
    if (rc != 0) { fprintf(stderr, "run: boot failed (%d)\n", rc); return 1; }
    poll_stubs(boot_os_field());
    if (g_first_own_field == 0xFFFFFFFFu) g_frames_at_own = pp_ld_u32(0x80142AFCu);
    out("PLAYABLE %s first_own_stub_field=%d first_own_stub=0x%08X frames_before=%u\n", g_name,
        g_first_own_field == 0xFFFFFFFFu ? -1 : (int)g_first_own_field, g_first_own_addr, g_frames_at_own);
    out("SUMMARY %s fields=%u frames=%u first_stub_field=%s%d stubs=%d swaps=%u gfx=%u audio=%u ai=%u si=%u pi=%u res=%u inflates=%u threads=%d stack_hw=0x%X/0x%X state=0x%08X game_mode=%d players=%d\n",
        g_name, boot_os_field(), pp_ld_u32(0x80142AFCu),
        g_first_stub_field == 0xFFFFFFFFu ? "none:" : "", g_first_stub_field == 0xFFFFFFFFu ? -1 : (int)g_first_stub_field,
        g_nstubs_seen, boot_stats.swaps, boot_stats.gfx_tasks, boot_stats.audio_tasks, boot_stats.ai_events, boot_stats.si_reads,
        boot_stats.pi_dmas, boot_stats.res_loads, boot_stats.inflates, boot_os_thread_count(),
        boot_os_stack_high_water(), boot_os_stack_slice(), pp_ld_u32(0x801174B4u), pp_ld_s32(0x8014A110u), pp_ld_s16(0x8014A108u));
    if (cfg.verbose || g_trace) boot_os_dump(stdout);
    if (g_rep) fclose(g_rep);
    fflush(stdout);
    _exit(0);   /* the N64 threads are parked host threads: do not unwind them */
}
