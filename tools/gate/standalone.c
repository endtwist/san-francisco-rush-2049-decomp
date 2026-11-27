/* tools/gate/standalone.c — snapshot-free venue start experiment / gate.
 *
 * Boots the decompiled game from power-on (game/boot boot_run, resources
 * folder only), drives pad 1 to the main menu with the title_menu script, then at
 * --inject FIELD writes the menu outputs of a venue (file: "ADDR SIZE VALUE" lines,
 * the addresses the ROM's own menus write, references/rom-and-resources.md) and the state request
 * the car-select screen makes when it confirms (0x800B5570(0x40000): 0x803A1F90),
 * and lets the game's own code run the race load (0x800CA3B4 -> 0x800FBF88 setup
 * -> pre-GO grid). Reports every stub reached and, with --dump-at-grid FILE,
 * writes the 8 MB mirror (big-endian) at the retrace on which 0x801174B4 first
 * holds 0x200000 (the first race frame) after N extra fields (--grid-delay).
 *
 * usage: standalone --resources DIR --script F --inject FIELD --menu FILE
 *                   [--fields N] [--dump-at-grid FILE] [--grid-delay N] [--name N]
 * Development / gate tool; never part of the app. */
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

typedef struct { u32 field; u16 buttons; s8 x, y; u32 hold; int pad; } Step;
static Step g_steps[1024]; static int g_nsteps;
typedef struct { u32 addr; int size; u32 val; } Poke;
static Poke g_pokes[65536]; static int g_npokes;
static u32 g_fields = 1800, g_inject = 0xFFFFFFFFu, g_grid_field = 0, g_grid_delay = 0;
static u32 g_dump_field = 0xFFFFFFFFu; static const char *g_dump_field_file;
static const char *g_dump_state_file; static u32 g_dump_state = 0xFFFFFFFFu; static int g_dumped_state;
static const char *g_dump_inject, *g_dump_grid, *g_name = "venue";
static int g_nstubs_seen, g_injected, g_dumped;
static u32 g_last_state = 0xFFFFFFFFu, g_last_prev = 0xFFFFFFFFu;

extern void (*race_load_spin_hook)(void);   /* game/race/race_load.c */

static void dump_mirror(const char *p);
static void poll_stubs(u32 field)
{
    u32 addr[4096]; long cnt[4096]; const char *lab[4096];
    int n = pp_stub_stats(addr, cnt, lab, 4096);
    for (int i = g_nstubs_seen; i < n && i < 4096; i++)
        printf("STUB %s field=%u frames=%u addr=0x%08X label=%s state=0x%08X\n", g_name, field, pp_ld_u32(0x80142AFCu),
               addr[i], lab[i] ? lab[i] : "?", pp_ld_u32(0x801174B4u));
    if (n > g_nstubs_seen) g_nstubs_seen = n;
    fflush(stdout);
}

static void dump_mirror(const char *p)
{
    FILE *d = fopen(p, "wb");
    if (d) { fwrite(gc_rdram, 1, GC_RDRAM_SIZE, d); fclose(d); printf("DUMP %s %s field=%u\n", g_name, p, boot_os_field()); }
}

static int on_retrace(void *user, u32 field)
{
    (void)user;
    poll_stubs(field);
    if (field == g_dump_field && g_dump_field_file) dump_mirror(g_dump_field_file);
    if (!g_injected && field >= g_inject) {
        if (pp_ld_u32(0x801174B4u) != 0x10u) { printf("INJECT %s field=%u: state 0x%08X is not the main menu\n", g_name, field, pp_ld_u32(0x801174B4u)); return 1; }
        if (g_dump_inject) dump_mirror(g_dump_inject);
        for (int i = 0; i < g_npokes; i++) {
            Poke *p = &g_pokes[i];
            if (p->size == 1) pp_st_u8(p->addr, (u8)p->val);
            else if (p->size == 2) pp_st_u16(p->addr, (u16)p->val);
            else pp_st_u32(p->addr, p->val);
        }
        pp_st_u32(0x801174B8u, 0x40000u);   /* the car-select confirm's request (0x803A1F90) */
        g_injected = 1;
        printf("INJECT %s field=%u pokes=%d\n", g_name, field, g_npokes);
    }
    u32 st = pp_ld_u32(0x801174B4u), pv = pp_ld_u32(0x801174B8u);
    if (st != g_last_state || pv != g_last_prev) {
        printf("STATE %s field=%u state=0x%08X prev=0x%08X frames=%u res=%u inflates=%u\n", g_name, field, st, pv,
               pp_ld_u32(0x80142AFCu), boot_stats.res_loads, boot_stats.inflates);
        g_last_state = st; g_last_prev = pv;
    }
    if (g_injected && !g_dumped_state && st == g_dump_state && g_dump_state_file) { dump_mirror(g_dump_state_file); g_dumped_state = 1; }
    if (g_injected && !g_grid_field && (st & 0x200000u)) g_grid_field = field;
    if (g_grid_field && !g_dumped && field >= g_grid_field + g_grid_delay) {
        if (g_dump_grid) dump_mirror(g_dump_grid);
        g_dumped = 1;
    }
    fflush(stdout);
    return field >= g_fields;
}

/* --dump-call ADDR FILE: the mirror at the first entry of the port at ADDR after the injection */
static u32 g_dump_call = 0; static const char *g_dump_call_file; static int g_dumped_call;
static void on_reach(const PPPortInfo *p)
{
    if (g_injected && !g_dumped_call && p && p->addr == g_dump_call) { g_dumped_call = 1; dump_mirror(g_dump_call_file); }
}

static void on_abort(int sig)
{
    (void)sig;
    poll_stubs(boot_os_field());
    printf("DIED %s field=%u thread=%s frames=%u state=0x%08X\n", g_name, boot_os_field(), boot_os_current_name(),
           pp_ld_u32(0x80142AFCu), pp_ld_u32(0x801174B4u));
    boot_os_dump(stdout);
    if (getenv("SA_DUMP_ON_DIE")) dump_mirror(getenv("SA_DUMP_ON_DIE"));
    fflush(stdout);
    _exit(3);
}

static void on_pad(void *user, int ch, u16 *b, s8 *x, s8 *y, int *present)
{
    (void)user;
    *present = 1;
    u32 f = boot_os_field();
    for (int i = 0; i < g_nsteps; i++) {
        if (g_steps[i].field > f) break;
        if (g_steps[i].pad != ch) continue;
        if (g_steps[i].hold && f >= g_steps[i].field + g_steps[i].hold) { *b = 0; *x = g_steps[i].x; *y = g_steps[i].y; }
        else { *b = g_steps[i].buttons; *x = g_steps[i].x; *y = g_steps[i].y; }
    }
}

static void load_script(const char *p)
{
    FILE *f = fopen(p, "r"); char line[256];
    if (!f) { fprintf(stderr, "standalone: cannot open %s\n", p); exit(2); }
    while (fgets(line, sizeof line, f)) {
        char *h = strchr(line, '#'); if (h) *h = 0;
        unsigned fl, bt, hold = 0; int x = 0, y = 0, pad = 0;
        int k = sscanf(line, "%u %x %d %d %u %d", &fl, &bt, &x, &y, &hold, &pad);
        if (k < 2 || g_nsteps >= 1024) continue;
        g_steps[g_nsteps++] = (Step){ fl, (u16)bt, (s8)x, (s8)y, k >= 5 ? hold : 0, k >= 6 ? (pad & 3) : 0 };
    }
    fclose(f);
}

static void load_menu(const char *p)
{
    FILE *f = fopen(p, "r"); char line[256];
    if (!f) { fprintf(stderr, "standalone: cannot open %s\n", p); exit(2); }
    while (fgets(line, sizeof line, f)) {
        char *h = strchr(line, '#'); if (h) *h = 0;
        unsigned a, v; int s;
        if (sscanf(line, "%x %d %x", &a, &s, &v) == 3 && g_npokes < 65536) g_pokes[g_npokes++] = (Poke){ a, s, v };
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    BootConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.resources = getenv("RUSH_RESOURCES");
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--resources") && i + 1 < argc) cfg.resources = argv[++i];
        else if (!strcmp(argv[i], "--fields") && i + 1 < argc) g_fields = (u32)strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) load_script(argv[++i]);
        else if (!strcmp(argv[i], "--menu") && i + 1 < argc) load_menu(argv[++i]);
        else if (!strcmp(argv[i], "--inject") && i + 1 < argc) g_inject = (u32)strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--dump-state") && i + 2 < argc) { g_dump_state = (u32)strtoul(argv[++i], 0, 16); g_dump_state_file = argv[++i]; }
        else if (!strcmp(argv[i], "--dump-call") && i + 2 < argc) { g_dump_call = (u32)strtoul(argv[++i], 0, 16); g_dump_call_file = argv[++i]; pp_port_reach_hook = on_reach; }
        else if (!strcmp(argv[i], "--dump-field") && i + 2 < argc) { g_dump_field = (u32)strtoul(argv[++i], 0, 0); g_dump_field_file = argv[++i]; }
        else if (!strcmp(argv[i], "--dump-at-inject") && i + 1 < argc) g_dump_inject = argv[++i];
        else if (!strcmp(argv[i], "--dump-at-grid") && i + 1 < argc) g_dump_grid = argv[++i];
        else if (!strcmp(argv[i], "--grid-delay") && i + 1 < argc) g_grid_delay = (u32)strtoul(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "--name") && i + 1 < argc) g_name = argv[++i];
        else if (!strcmp(argv[i], "--verbose")) cfg.verbose = 1;
        else { fprintf(stderr, "standalone: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!cfg.resources) { fprintf(stderr, "standalone: --resources DIR required\n"); return 2; }
    cfg.hooks.retrace = on_retrace;
    cfg.hooks.pad = on_pad;
    signal(SIGABRT, on_abort);
    race_load_spin_hook = boot_os_spin;
    int rc = boot_run(&cfg);
    if (rc != 0) { fprintf(stderr, "standalone: boot failed (%d)\n", rc); return 1; }
    poll_stubs(boot_os_field());
    printf("SUMMARY %s fields=%u frames=%u stubs=%d state=0x%08X grid_field=%u game_mode=%d players=%d res=%u inflates=%u\n",
           g_name, boot_os_field(), pp_ld_u32(0x80142AFCu), g_nstubs_seen, pp_ld_u32(0x801174B4u), g_grid_field,
           pp_ld_s32(0x8014A110u), pp_ld_s16(0x8014A108u), boot_stats.res_loads, boot_stats.inflates);
    fflush(stdout);
    _exit(0);
}
