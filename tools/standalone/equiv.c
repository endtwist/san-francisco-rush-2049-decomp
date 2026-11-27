/* tools/standalone/equiv.c — development check for references/rom-and-resources.md: boots the game
 * (game/boot) with a pad script and writes the 8 MB mirror (big-endian) at the
 * listed fields, so tools/standalone/equiv.sh can compare the pre-074 loader (whole
 * code images + the 1 MB boot.bin copy) with the references/rom-and-resources.md loader (data sections only)
 * byte for byte outside the code ranges.
 *   equiv --resources DIR --script FILE --out PREFIX --at F1,F2,...
 * Writes PREFIX_<field>.bin. Never part of the app. */
#include "boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("runtime/pp_mem.h")
#include "runtime/pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif

typedef struct { u32 field; u16 b; s8 x, y; u32 hold; int pad; } Step;
static Step g_st[4096]; static int g_n;
static u32 g_at[64]; static int g_nat;
static const char *g_out;
static u32 g_last;

static int on_retrace(void *u, u32 field)
{
    (void)u;
    for (int i = 0; i < g_nat; i++)
        if (g_at[i] == field) {
            char p[1024];
            snprintf(p, sizeof p, "%s_%u.bin", g_out, field);
            FILE *f = fopen(p, "wb");
            if (f) { fwrite(gc_rdram, 1, GC_RDRAM_SIZE, f); fclose(f); }
            printf("DUMP %s field=%u state=0x%08X frames=%u\n", p, field, pp_ld_u32(0x801174B4u), pp_ld_u32(0x80142AFCu));
        }
    return field >= g_last;
}

static void on_pad(void *u, int ch, u16 *b, s8 *x, s8 *y, int *present)
{
    (void)u;
    *present = 1;
    u32 f = boot_os_field();
    for (int i = 0; i < g_n; i++) {
        if (g_st[i].field > f) break;
        if (g_st[i].pad != ch) continue;
        if (g_st[i].hold && f >= g_st[i].field + g_st[i].hold) { *b = 0; *x = g_st[i].x; *y = g_st[i].y; }
        else { *b = g_st[i].b; *x = g_st[i].x; *y = g_st[i].y; }
    }
}

int main(int argc, char **argv)
{
    BootConfig cfg; memset(&cfg, 0, sizeof cfg);
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--resources")) cfg.resources = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) g_out = argv[i + 1];
        else if (!strcmp(argv[i], "--at")) {
            for (char *t = strtok(argv[i + 1], ","); t && g_nat < 64; t = strtok(NULL, ",")) {
                g_at[g_nat] = (u32)strtoul(t, 0, 0);
                if (g_at[g_nat] > g_last) g_last = g_at[g_nat];
                g_nat++;
            }
        } else if (!strcmp(argv[i], "--script")) {
            FILE *f = fopen(argv[i + 1], "r");
            char line[256];
            while (f && fgets(line, sizeof line, f)) {
                char *h = strchr(line, '#'); if (h) *h = 0;
                unsigned fl, bt; int x = 0, y = 0; unsigned hold = 0; int pad = 0;
                int k = sscanf(line, "%u %x %d %d %u %d", &fl, &bt, &x, &y, &hold, &pad);
                if (k < 2 || g_n >= 4096) continue;
                g_st[g_n++] = (Step){ fl, (u16)bt, (s8)x, (s8)y, k >= 5 ? hold : 0, k >= 6 ? (pad & 3) : 0 };
            }
            if (f) fclose(f);
        }
    }
    if (!cfg.resources || !g_out || !g_nat) { fprintf(stderr, "usage: equiv --resources DIR --script F --out PREFIX --at F1,F2\n"); return 2; }
    cfg.hooks.retrace = on_retrace;
    cfg.hooks.pad = on_pad;
    return boot_run(&cfg) == 0 ? 0 : 1;
}
