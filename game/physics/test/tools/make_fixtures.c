/* make_fixtures: cut the RDRAM slices the physics fixtures need out of full
 * mupen64plus dumps (either byte order) into small GCFX files.
 * usage: make_fixtures <out.gcfx> <dump.bin>
 * Slices: 6 car structs (0x8014A250 + k*0x808), each car's type/type2
 * tables (0xB0 bytes), pipeline + AI globals, AI integrators, AI states. */
#include "../car_physics.h"
#include <stdio.h>

int main(int argc, char** argv)
{
    if (argc != 3) { fprintf(stderr, "usage: %s out.gcfx dump.bin\n", argv[0]); return 2; }
    if (gc_rdram_load_dump(argv[2]) < 0) return 1;
    GcSlice s[64];
    int n = 0;
    for (int k = 0; k < 6; k++) {
        u32 c = 0x8014A250u + (u32)k * 0x808u;
        s[n++] = (GcSlice){ c, 0x808 };
        u32 t = gc_r32(c), t2 = gc_r32(c + 4);
        int dup = 0;
        for (int j = 0; j < n; j++) if (s[j].addr == t) dup = 1;
        if (!dup && gc_addr_valid(t, 0xB0)) s[n++] = (GcSlice){ t, 0xB0 };
        dup = 0;
        for (int j = 0; j < n; j++) if (s[j].addr == t2) dup = 1;
        if (!dup && gc_addr_valid(t2, 0xB0)) s[n++] = (GcSlice){ t2, 0xB0 };
    }
    s[n++] = (GcSlice){ 0x801243B0, 0x30 };   /* engine/pipeline globals  */
    s[n++] = (GcSlice){ 0x80124450, 0x30 };   /* AI consts                */
    s[n++] = (GcSlice){ 0x80123880, 0x10 };   /* vec3_inv_len epsilon     */
    s[n++] = (GcSlice){ 0x801239D0, 0x10 };   /* rot X/Y dead-zones       */
    s[n++] = (GcSlice){ 0x80123B00, 0x10 };   /* rot Z dead-zone          */
    s[n++] = (GcSlice){ 0x80110EC0, 30 * 4 }; /* gear-ratio table         */
    s[n++] = (GcSlice){ 0x801161D0, 0x20 };   /* AI difficulty tables     */
    s[n++] = (GcSlice){ 0x80153F20, 0x70 };   /* AI integrators           */
    s[n++] = (GcSlice){ 0x801543C0, 0x10 };   /* AI difficulty byte etc.  */
    s[n++] = (GcSlice){ 0x8014A110, 0x4 };    /* gTrackDataA word0        */
    s[n++] = (GcSlice){ 0x801427A0, 0x4 };    /* reinit flag byte         */
    s[n++] = (GcSlice){ 0x80142760, 0x8 };
    s[n++] = (GcSlice){ 0x80152B2C, 6 * 0x3B8 }; /* AI states            */
    s[n++] = (GcSlice){ 0x80000400, 0x10 };   /* boot entry (byte-order proof) */
    if (gc_fixture_save(argv[1], s, n) != 0) { fprintf(stderr, "write failed\n"); return 1; }
    printf("%s: %d slices from %s\n", argv[1], n, argv[2]);
    return 0;
}
