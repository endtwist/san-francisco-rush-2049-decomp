/* tools/port/bootcap.c — RDRAM captures + port reach of the BOOTED game.
 *
 * Boots the decompiled game from its own spine exactly as tools/playable/run does
 * (same game/boot sources, same script format, same production library) and
 *   --at F1,F2,..  writes the 8 MB mirror (big-endian; the oracle auto-detects) at
 *                  the start of each listed field to OUT/NAME_fNNNNN.bin;
 *   --reach FILE   writes every port the run entered through the dispatch
 *                  (pp_run_port): ADDR NAME CALLS FIRST_FIELD, in reach order.
 * The captures are oracle STARTING states only (ROM code and C port run from the
 * identical state); they are archived under dumps/ported/boot/.
 *
 * usage: bootcap --resources DIR --script FILE --fields N --name NAME --out DIR
 *                [--at F1,F2,..] [--reach FILE]
 * Built by tools/port/bootcap.sh (source list taken from tools/playable/run). */
#include "boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("runtime/pp_mem.h")
#include "runtime/pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif

typedef struct { u32 field; u16 buttons; s8 x, y; u32 hold; } Step;
static Step g_steps[4096];
static int g_nsteps;
static u32 g_fields = 600, g_at[256];
static int g_nat;
static const char *g_name = "boot", *g_out = ".", *g_reach;

typedef struct { const PPPortInfo *p; long calls; u32 first; } Reach;
static Reach g_r[8192];
static int g_nr;

static const PPPortInfo *g_last;
static void on_reach(const PPPortInfo *p)
{
    g_last = p;
    for (int i = g_nr - 1; i >= 0; i--)
        if (g_r[i].p == p) { g_r[i].calls++; return; }
    if (g_nr < 8192) g_r[g_nr++] = (Reach){ p, 1, boot_os_field() };
}

static int on_retrace(void *user, u32 field)
{
    (void)user;
    for (int i = 0; i < g_nat; i++)
        if (g_at[i] == field) {
            char path[1024];
            snprintf(path, sizeof path, "%s/%s_f%05u.bin", g_out, g_name, field);
            FILE *d = fopen(path, "wb");
            if (d) { fwrite(gc_rdram, 1, GC_RDRAM_SIZE, d); fclose(d); }
            printf("CAPTURE %s field=%u frames=%u state=0x%08X -> %s\n", g_name, field,
                   pp_ld_u32(0x80142AFCu), pp_ld_u32(0x801174B4u), path);
            fflush(stdout);
        }
    return field >= g_fields;
}

static void on_pad(void *user, int ch, u16 *b, s8 *x, s8 *y, int *present)
{
    (void)user;
    *present = 1;
    if (ch != 0) return;
    u32 f = boot_os_field();
    for (int i = 0; i < g_nsteps; i++) {
        if (g_steps[i].field > f) break;
        if (g_steps[i].hold && f >= g_steps[i].field + g_steps[i].hold) { *b = 0; *x = g_steps[i].x; *y = g_steps[i].y; }
        else { *b = g_steps[i].buttons; *x = g_steps[i].x; *y = g_steps[i].y; }
    }
}

static void load_script(const char *p)
{
    FILE *f = fopen(p, "r");
    if (!f) { fprintf(stderr, "bootcap: cannot open script %s\n", p); exit(2); }
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *h = strchr(line, '#'); if (h) *h = 0;
        unsigned fl, bt; int x = 0, y = 0; unsigned hold = 0;
        int k = sscanf(line, "%u %x %d %d %u", &fl, &bt, &x, &y, &hold);
        if (k < 2 || g_nsteps >= 4096) continue;
        g_steps[g_nsteps++] = (Step){ fl, (u16)bt, (s8)x, (s8)y, k >= 5 ? hold : 0 };
    }
    fclose(f);
}

static void write_reach(void)
{
    if (!g_reach) return;
    FILE *f = fopen(g_reach, "w");
    if (!f) return;
    fprintf(f, "# ADDR NAME CALLS FIRST_FIELD  (tools/port/bootcap.c, run %s, %u fields)\n", g_name, g_fields);
    for (int i = 0; i < g_nr; i++)
        fprintf(f, "%08X %s %ld %u\n", g_r[i].p->addr, g_r[i].p->name, g_r[i].calls, g_r[i].first);
    fclose(f);
}

static void on_abort(int sig)
{
    (void)sig;
    pp_port_reach_hook = NULL;
    write_reach();
    printf("BOOTCAP %s DIED field=%u frames=%u state=0x%08X ports_reached=%d in_port=%s@0x%08X last_entered=%s\n", g_name,
           boot_os_field(), pp_ld_u32(0x80142AFCu), pp_ld_u32(0x801174B4u), g_nr,
           pp_cur_port ? pp_cur_port->name : "-", pp_cur_port ? pp_cur_port->addr : 0u, g_last ? g_last->name : "-");
    fflush(stdout);
    _exit(3);
}

int main(int argc, char **argv)
{
    BootConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.resources = getenv("RUSH_RESOURCES");
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--resources") && i + 1 < argc) cfg.resources = argv[++i];
        else if (!strcmp(argv[i], "--fields") && i + 1 < argc) g_fields = (u32)strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) load_script(argv[++i]);
        else if (!strcmp(argv[i], "--name") && i + 1 < argc) g_name = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) g_out = argv[++i];
        else if (!strcmp(argv[i], "--reach") && i + 1 < argc) g_reach = argv[++i];
        else if (!strcmp(argv[i], "--at") && i + 1 < argc) {
            for (char *s = argv[++i]; *s && g_nat < 256; ) {
                g_at[g_nat++] = (u32)strtoul(s, &s, 0);
                if (*s == ',') s++;
            }
        }
        else { fprintf(stderr, "bootcap: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!cfg.resources) { fprintf(stderr, "bootcap: --resources DIR required\n"); return 2; }
    cfg.hooks.retrace = on_retrace;
    cfg.hooks.pad = on_pad;
    pp_port_reach_hook = on_reach;
    signal(SIGABRT, on_abort);
    int rc = boot_run(&cfg);
    pp_port_reach_hook = NULL;
    write_reach();
    printf("BOOTCAP %s fields=%u frames=%u state=0x%08X ports_reached=%d rc=%d\n", g_name, boot_os_field(),
           pp_ld_u32(0x80142AFCu), pp_ld_u32(0x801174B4u), g_nr, rc);
    fflush(stdout);
    _exit(rc ? 1 : 0);
}
