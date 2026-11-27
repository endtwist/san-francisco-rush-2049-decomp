/* tools/render/rdl_live.c — live per-frame display-list build check.
 *
 *   rdl_live DUMP [--task N] [--steps begin,draw,end] [-v] [--write OUT.bin]
 *
 * The game builds each frame's gfx task in three places (traced from the ROM,
 * references/display-lists-and-textures.md):
 *   frame begin  0x800EDDC0 (gfx thread, VI event)   DL header + 2D-list begin 0x800A4934
 *   frame draw   0x800A04C4(0) (game thread)          per-view scene (render_view) + HUD sprite list
 *   frame end    0x800EDACC (gfx thread, msg 2750)   text console 0x800ED804, 2D-list close
 *                                                    0x800A48C8, G_DL/FULLSYNC/ENDDL, OSTask fill, submit
 * This tool runs those three through the PRODUCTION dispatch (hand > merged
 * registry > host shim > loud stub) on a dump's RDRAM with the dump's newest
 * buffer index, and compares the bytes it writes (main DL, 2D list, matrix
 * pool, OSTask) with what the ROM wrote into the same buffers in the dump.
 */
#include "rdl.h"
#include "rdl_live.h"
#include "rdl_live_check.h"
#include "pp_rt.h"
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
const PPPortInfo *const *rdl_hud_vararg_ports(void);

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static uint8_t *load_dump(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) { perror(path); return NULL; }
    uint8_t *d = calloc(1, 0x800000);
    int n = gzread(f, d, 0x800000);
    gzclose(f);
    if (n < 0x400000) { fprintf(stderr, "%s: short dump\n", path); free(d); return NULL; }
    uint32_t be = ((uint32_t)d[0] << 24) | (d[1] << 16) | (d[2] << 8) | d[3];
    uint32_t le = ((uint32_t)d[3] << 24) | (d[2] << 16) | (d[1] << 8) | d[0];
    if ((be & 0xFFFFFF00u) != 0x3C1A8000u) {
        if ((le & 0xFFFFFF00u) != 0x3C1A8000u) { fprintf(stderr, "%s: byte order?\n", path); free(d); return NULL; }
        for (size_t i = 0; i + 4 <= 0x800000; i += 4) {
            uint8_t a = d[i], b = d[i + 1];
            d[i] = d[i + 3]; d[i + 1] = d[i + 2]; d[i + 2] = b; d[i + 3] = a;
        }
    }
    return d;
}

int main(int argc, char **argv)
{
    const char *dump = NULL, *wr = NULL;
    int verbose = 0, task = -1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) verbose++;
        else if (!strcmp(argv[i], "--task") && i + 1 < argc) task = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--write") && i + 1 < argc) wr = argv[++i];
        else dump = argv[i];
    }
    if (!dump) { fprintf(stderr, "usage: rdl_live DUMP [--task N] [-v]\n"); return 2; }
    uint8_t *orig = load_dump(dump);
    if (!orig) return 1;

    pp_rt_init();
    pp_hand_add_list(rdl_hud_vararg_ports());   /* as the app does (rdl_hud.c header) */
    RdlLiveReport rep;
    int rc = rdl_live_check(orig, task, verbose, &rep);
    printf("%s: %s\n", dump, rep.summary);
    if (wr) {
        FILE *f = fopen(wr, "wb");
        if (f) { fwrite(gc_rdram, 1, 0x800000, f); fclose(f); }
    }
    free(orig);
    return rc;
}
