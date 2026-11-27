/* game/tests/oracle/test/stubscan.c — production stub inventory on real dumps
 *. Linked exactly like a production consumer
 * (libgamecore_ported.a: merged registry + hand adapters + shims + the loud,
 * counting stub; NO mipsi, no ROM code runs).
 *
 *   stubscan -roots FILE [-frames N] [-ms T] [-static FILE] -o OUT.tsv DUMP...
 *
 * For every dump (8 MB RDRAM, raw or gz, either word order): load it into the
 * mirror, then N times run every root of FILE in order through pp_call (one
 * "frame" of the per-frame callees of the game loop), each under a fault
 * guard (pp_fault -> longjmp) and a wall-clock watchdog (T ms, SIGALRM: a
 * port spinning on a flag nothing in a static snapshot clears). Every pp_call
 * that reached the production stub is counted per ROM address
 * (pp_stub_stats); the first root that reached it is recorded.
 * Roots file lines:  ADDR SIG NAME [ARG...]   (ARG: hex/dec words, f:<float>)
 * -static FILE: addresses (one per line) to classify as shim / stub (the
 * shim table is consulted before the stub in production).
 * Output TSV:
 *   STUB  addr label calls dumps first_root first_dump
 *   ROOT  name dump frame status(ok|fault|timeout) detail
 *   STATIC addr shim|stub */
#include "pp_rt.h"
#include "../../../runtime/shims/pp_shims.h"
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <zlib.h>
#include "../../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

int pp_stub_stats(u32 *addr, long *count, const char **label, int max);
void pp_stub_stats_reset(void);
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

#define MAXR 64
#define MAXS 4096
static struct { u32 addr; char sig[16]; char name[64]; int n; PPArg a[8]; } g_root[MAXR];
static int g_nroot;
static long g_calls[MAXS]; static int g_dumps[MAXS]; static char g_first_root[MAXS][64]; static char g_first_dump[MAXS][96];
static u32 g_addr[MAXS]; static const char *g_lab[MAXS]; static int g_n;

static sigjmp_buf g_jb;
static volatile sig_atomic_t g_armed;
static void on_alarm(int s) { (void)s; if (g_armed) siglongjmp(g_jb, 2); }

static int load_dump(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) return -1;
    gc_rdram_init();
    int n = gzread(f, gc_rdram, GC_RDRAM_SIZE);
    gzclose(f);
    if (n != (int)GC_RDRAM_SIZE) return -1;
    if (!(gc_rdram[0x400] == 0x3C && gc_rdram[0x401] == 0x08)) gc_deswap_words(gc_rdram, GC_RDRAM_SIZE);
    return 0;
}

static int find(u32 a) { for (int i = 0; i < g_n; i++) if (g_addr[i] == a) return i; return -1; }

int main(int argc, char **argv)
{
    const char *roots = NULL, *out = NULL, *stat = NULL;
    int frames = 2, ms = 2000;
    const char *dumps[512]; int nd = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-roots") && i + 1 < argc) roots = argv[++i];
        else if (!strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "-frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-ms") && i + 1 < argc) ms = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-static") && i + 1 < argc) stat = argv[++i];
        else if (nd < 512) dumps[nd++] = argv[i];
    }
    if (!roots || !out) { fprintf(stderr, "usage: stubscan -roots FILE [-frames N] [-ms T] [-static FILE] -o OUT.tsv DUMP...\n"); return 2; }
    FILE *rf = fopen(roots, "r");
    if (!rf) { fprintf(stderr, "cannot open %s\n", roots); return 2; }
    char line[512];
    while (fgets(line, sizeof line, rf) && g_nroot < MAXR) {
        char *h = strchr(line, '#'); if (h) *h = 0;
        char *tok = strtok(line, " \t\r\n");
        if (!tok) continue;
        g_root[g_nroot].addr = (u32)strtoul(tok, NULL, 16);
        tok = strtok(NULL, " \t\r\n"); snprintf(g_root[g_nroot].sig, 16, "%s", tok && strcmp(tok, "-") ? tok : "");
        tok = strtok(NULL, " \t\r\n"); snprintf(g_root[g_nroot].name, 64, "%s", tok ? tok : "?");
        int k = 0;
        while ((tok = strtok(NULL, " \t\r\n")) && k < 8) {
            if (!strncmp(tok, "f:", 2)) g_root[g_nroot].a[k++] = pp_af((f32)atof(tok + 2));
            else g_root[g_nroot].a[k++] = pp_ai((u32)strtoul(tok, NULL, 0));
        }
        for (; k < (int)strlen(g_root[g_nroot].sig) && k < 8; k++) g_root[g_nroot].a[k] = pp_ai(0);
        g_root[g_nroot].n = (int)strlen(g_root[g_nroot].sig);
        g_nroot++;
    }
    fclose(rf);
    FILE *o = fopen(out, "w");
    if (!o) { fprintf(stderr, "cannot write %s\n", out); return 2; }
    setenv("PP_STUB_QUIET", "1", 1);
    pp_registry_start();
    signal(SIGALRM, on_alarm);
    for (int d = 0; d < nd; d++) {
        const char *dn = strrchr(dumps[d], '/') ? strrchr(dumps[d], '/') + 1 : dumps[d];
        if (load_dump(dumps[d])) { fprintf(o, "ROOT\t-\t%s\t0\tskip\tcannot load\n", dn); continue; }
        int hit[MAXS]; memset(hit, 0, sizeof hit);
        for (int fr = 0; fr < frames; fr++)
            for (int r = 0; r < g_nroot; r++) {
                u32 sa[MAXS]; long sc[MAXS]; const char *sl[MAXS];
                int n0 = pp_stub_stats(sa, sc, sl, MAXS);
                long before[MAXS]; for (int i = 0; i < n0; i++) before[i] = sc[i];
                pp_sp = PP_STACK_TOP; pp_port_reset();
                jmp_buf fj; pp_fault_jmp = &fj;
                const char *status = "ok"; char detail[220] = "";
                struct itimerval it = { { 0, 0 }, { ms / 1000, ms % 1000 * 1000 } };
                int rc = sigsetjmp(g_jb, 1);
                if (rc == 0 && setjmp(fj) == 0) {
                    g_armed = 1; setitimer(ITIMER_REAL, &it, NULL);
                    pp_call(g_root[r].addr, g_root[r].sig, g_root[r].name, g_root[r].n, g_root[r].a);
                } else if (rc == 2) { status = "timeout"; snprintf(detail, sizeof detail, "> %d ms", ms); }
                else { status = "fault"; snprintf(detail, sizeof detail, "%s", pp_fault_msg); }
                g_armed = 0;
                struct itimerval z = { { 0, 0 }, { 0, 0 } }; setitimer(ITIMER_REAL, &z, NULL);
                pp_fault_jmp = NULL;
                fprintf(o, "ROOT\t%s\t%s\t%d\t%s\t%s\n", g_root[r].name, dn, fr, status, detail);
                int n1 = pp_stub_stats(sa, sc, sl, MAXS);
                for (int i = 0; i < n1; i++) {
                    long dlt = sc[i] - (i < n0 ? before[i] : 0);
                    if (dlt <= 0) continue;
                    int k = find(sa[i]);
                    if (k < 0 && g_n < MAXS) {
                        k = g_n++; g_addr[k] = sa[i]; g_lab[k] = sl[i];
                        snprintf(g_first_root[k], 64, "%s", g_root[r].name); snprintf(g_first_dump[k], 96, "%s", dn);
                    }
                    if (k < 0) continue;
                    g_calls[k] += dlt;
                    if (!hit[k]) { hit[k] = 1; g_dumps[k]++; }
                }
            }
    }
    for (int k = 0; k < g_n; k++)
        fprintf(o, "STUB\t0x%08X\t%s\t%ld\t%d\t%s\t%s\n", g_addr[k], g_lab[k] ? g_lab[k] : "?", g_calls[k], g_dumps[k],
                g_first_root[k], g_first_dump[k]);
    /* : GC_STUB sites (hand-lane C stand-ins) the same runs
     * executed, cumulative for the process */
    for (const GcStubSite *st = gc_stub_sites(); st; st = st->next) {
        const char *f = strrchr(st->file, '/');
        const char *g = f ? f : st->file;
        if (f) { const char *p = st->file; const char *q = NULL; for (; (p = strstr(p, "game/")); p++) q = p; if (q) g = q; }
        fprintf(o, "GCSTUB\t%s:%d\t%s\t%ld\n", g, st->line, st->why, st->count);
    }
    if (stat) {
        FILE *sf = fopen(stat, "r");
        while (sf && fgets(line, sizeof line, sf)) {
            u32 a = (u32)strtoul(line, NULL, 16);
            if (!a) continue;
            fprintf(o, "STATIC\t0x%08X\t%s\n", a, pp_lookup(a) ? "port" : pp_shim_lookup(a) ? "shim" : "stub");
        }
        if (sf) fclose(sf);
    }
    fclose(o);
    printf("stubscan: %d dumps x %d frames x %d roots: %d distinct stub addresses reached\n", nd, frames, g_nroot, g_n);
    return 0;
}
