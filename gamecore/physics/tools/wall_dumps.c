/* gamecore/physics/tools/wall_dumps.c — the harness that produced the
 * wall-contact states dumps/physai/walls/ (docs/067 sec. 10). Development
 * tool, not part of any build or test.
 *
 * Headless app core (Rush2049-Mac gcb.c + libgamecore_app.a): loads a start
 * snapshot, holds full throttle (stick x SX from tick STEER_AFTER), wraps the
 * listed ROM addresses to count calls, logs the player car every 20 ticks.
 * ROMFC=1 runs 0x800C5644 as ROM code (pp_rom_unported_call = the validation
 * fallback rt/pp_fallback_rom.c compiled with
 * -Dpp_unported_call=pp_rom_unported_call -Dpp_set_ipa_map=pp_rom_set_ipa_map,
 * plus rt/mipsi.c). DUMPDIR/DUMPNAME/DUMPGAP/DUMPMAX: save the RDRAM as it was
 * before a tick in which 0x800C36A0 ran, at most DUMPMAX, DUMPGAP ticks apart.
 * Build (from the dir holding gcb.c, gcb.h, libgamecore_app.a, rom.o, mipsi.o):
 *   cc -O2 -std=gnu11 -o hd wall_dumps.c gcb.c rom.o mipsi.o libgamecore_app.a \
 *      -I. -I$GC -I$GC/core -I$GC/ported/rt -I$GC/ported -lz -lm
 * Used: ROMFC=1 DUMPDIR=.. DUMPNAME=battle1 DUMPGAP=120 DUMPMAX=4 hd snap_battle1.gz 900
 *       (battle4, obstacle1, track2 the same; stunt1: hd snap_stunt1.gz 900 50 200,
 *       DUMPNAME=stunt1s DUMPGAP=60). Without ROMFC the same command is the
 *       end-to-end wall check of the port (positions identical to ROMFC). */
#include "gcb.h"
#include "pp_rt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "mipsi.h"
PPRet pp_rom_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
static PPRet rom_fc(const PPArg *a) { return pp_rom_unported_call(0x800C5644u, "iii", "face_contact(ROM)", 3, a); }
static PPRet rom_cu(const PPArg *a) { return pp_rom_unported_call(0x800E56F8u, "i", "car_update(ROM)", 1, a); }
static PPPortInfo ri_fc = { "face_contact(ROM)", 0x800C5644u, "iii", 'v', 32, rom_fc, 'h' };
static PPPortInfo ri_cu = { "car_update(ROM)", 0x800E56F8u, "i", 'v', 32, rom_cu, 'h' };

#define NW 26
static const u32 waddr[NW] = {
  0x800C6404, 0x800C6AA0, 0x800BCEE4, 0x800CED3C, 0x800CF06C, 0x800ACA9C, 0x800AC9BC,
  0x800C3AD0, 0x800ADCE0, 0x80090B68, 0x800A1F18, 0x8009DD88, 0x8009DC50, 0x8009DD18,
  0x800E2A64, 0x800E32CC, 0x800D0424, 0x800E114C, 0x800E23A4, 0x800E4B58, 0x800E56F8,
  0x800AD128, 0x800ACC18, 0x800AD4C8, 0x800C5644, 0x800C36A0 };
static const PPPortInfo *wprev[NW];
static long wcount[NW];
static PPPortInfo winfo[NW];
#define W(i) static PPRet w##i(const PPArg *a) { wcount[i]++; if (!wprev[i]) { PPRet r; memset(&r,0,sizeof r); return pp_unported_call(waddr[i], "", "wrapped-unported", 0, a);} return wprev[i]->fn(a); }
W(0)W(1)W(2)W(3)W(4)W(5)W(6)W(7)W(8)W(9)W(10)W(11)W(12)W(13)W(14)W(15)W(16)W(17)W(18)W(19)W(20)W(21)W(22)W(23)W(24)W(25)
static PPRet (*wfn[NW])(const PPArg *) = {w0,w1,w2,w3,w4,w5,w6,w7,w8,w9,w10,w11,w12,w13,w14,w15,w16,w17,w18,w19,w20,w21,w22,w23,w24,w25};

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: h snap.gz [ticks] [sx] [steer_after]\n"); return 1; }
    int ticks = argc > 2 ? atoi(argv[2]) : 1200;
    int sx = argc > 3 ? atoi(argv[3]) : 0;
    int steer_after = argc > 4 ? atoi(argv[4]) : 0;
    int ai = getenv("AI") ? atoi(getenv("AI")) : 1;
    { u8 *buf = calloc(1, MIPSI_MEM_SIZE); gc_rdram = buf; pp_scratch = buf + 0x800000; mipsi_mem = buf; }
    gcb_init();
    if (getenv("ROMFC")) pp_hand_add(&ri_fc);
    if (gcb_load_snapshot(argv[1]) != 8 * 1024 * 1024) { fprintf(stderr, "load failed\n"); return 1; }
    if (getenv("ROMCU")) pp_hand_add(&ri_cu);
    if (!getenv("NOWRAP")) {
        for (int i = 0; i < NW; i++) {
            wprev[i] = pp_lookup(waddr[i]);
            if (!wprev[i]) continue;
            winfo[i] = *wprev[i];
            winfo[i].fn = wfn[i];
            pp_hand_add(&winfo[i]);
        }
    }
    for (int i = 0; i < NW; i++) {
        const PPPortInfo *p = pp_lookup(waddr[i]);
        printf("reg %08X %s\n", waddr[i], wprev[i] ? wprev[i]->name : "(none: STUB)");
    }
    int pc = gcb_player_car();
    printf("cars %d player %d track %d gs %08X\n", gcb_num_cars(), pc, gcb_track_id(), gcb_game_state());
    GcbCar c0; gcb_car(pc, &c0);
    float prev[3] = { c0.pos[0], c0.pos[1], c0.pos[2] };
    const char *ddir = getenv("DUMPDIR"), *dname = getenv("DUMPNAME");
    int dgap = getenv("DUMPGAP") ? atoi(getenv("DUMPGAP")) : 100, dmax = getenv("DUMPMAX") ? atoi(getenv("DUMPMAX")) : 3;
    int dlast = -100000, ndump = 0;
    static u8 prevmem[8 * 1024 * 1024];
    for (int t = 0; t < ticks; t++) {
        int s = t >= steer_after ? sx : 0;
        long c36 = wcount[25];
        if (ddir) memcpy(prevmem, gc_rdram, sizeof prevmem);
        gcb_set_pad(0, 0x8000, (int8_t)s, 0);
        long f0 = gcb_fault_count();
        gcb_step(GCB_STEP_INPUT | GCB_STEP_RACE | (ai ? GCB_STEP_AI : 0));
        GcbCar c; gcb_car(pc, &c);
        if (ddir && wcount[25] > c36 && t - dlast >= dgap && ndump < dmax) {
            char p[1024]; snprintf(p, sizeof p, "%s/%s_t%04d.bin", ddir, dname ? dname : "wall", t);
            FILE *f = fopen(p, "wb"); fwrite(prevmem, 1, sizeof prevmem, f); fclose(f);
            printf("DUMP %s (tick %d, contacts %ld)\n", p, t, wcount[25] - c36);
            dlast = t; ndump++;
        }
        if (t % 20 == 0 || gcb_fault_count() != f0)
            printf("t=%4d pos %9.2f %8.2f %9.2f v %7.2f gas %.2f steer %+.2f faults %ld  wallpre %ld wheel %ld\n",
                   t, c.pos[0], c.pos[1], c.pos[2], c.speed, c.gas, c.steer, gcb_fault_count(), wcount[0], wcount[1]);
    }
    printf("--- call counts\n");
    for (int i = 0; i < NW; i++) printf("%08X %-36s %ld\n", waddr[i], wprev[i] ? wprev[i]->name : "(none)", wcount[i]);
    printf("--- stubs\n");
    u32 sa[512]; long sc[512]; const char *sl[512];
    int n = pp_stub_stats(sa, sc, sl, 512);
    for (int i = 0; i < n; i++) printf("STUBHIT %08X %-32s %ld\n", sa[i], sl[i] ? sl[i] : "?", sc[i]);
    printf("faults %ld last: %s\n", gcb_fault_count(), gcb_last_fault());
    return 0;
}
