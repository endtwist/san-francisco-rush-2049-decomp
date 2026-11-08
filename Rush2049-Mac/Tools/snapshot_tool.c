/* Rush2049-Mac/Tools/snapshot_tool.c — writes an 8 MB RDRAM dump as the
 * de-swapped (big-endian) raw image the app loads (docs/061 sec 3).
 * Uses gamecore's own loader (gc_rdram_load_dump: auto-detects word-swapped
 * dumps via the boot word at phys 0x400, docs/041 sec 3.1). Not game code.
 *   snapshot_tool IN.bin OUT.raw */
#include "core.h"
#include <stdio.h>
int main(int argc, char **argv)
{
    if (argc != 3) { fprintf(stderr, "usage: %s in.bin out.raw\n", argv[0]); return 2; }
    gc_rdram_init();
    if (gc_rdram_load_dump(argv[1]) != (long)GC_RDRAM_SIZE) { fprintf(stderr, "load failed: %s\n", argv[1]); return 1; }
    if (gc_r32(0x80000400u) != 0x3C088003u) { fprintf(stderr, "boot word check failed: %s\n", argv[1]); return 1; }
    FILE *f = fopen(argv[2], "wb");
    if (!f || fwrite(gc_rdram, 1, GC_RDRAM_SIZE, f) != GC_RDRAM_SIZE) { fprintf(stderr, "write failed\n"); return 1; }
    fclose(f);
    return 0;
}
