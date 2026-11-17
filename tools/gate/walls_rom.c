/* tools/gate/walls_rom.c — ROM cross-check of the RUSH_SELFTEST=walls reference
 * ( P7). Dev / gate tool, not part of the app.
 *
 * Headless app core (Rush2049-Mac gcb.c + .gamecore/libgamecore_app.a), the same
 * flow as SelfTest.walls(): gcb_init, gcb_resources_init(<Resources>), then per
 * venue the game's own start (references/rom-and-resources.md: gcb_standalone_start, car 0, the first
 * race frame), AI on, full throttle (stunt1: stick +50 from tick 200), 900
 * ticks; prints the player car every EVERY ticks (default 20) and at 880.
 * The standalone mirror holds no code (the resources folder ships none, references/rom-and-resources.md);
 * with ROM=... the code sections (manifest kinds text / ucode) are copied into
 * the mirror from the emulator's first race frame of the same venue (the same
 * menu choices, dumps/standalone/emu/vNN_grid.bin.gz, CAPDIR) so that mipsi runs
 * the ROM's own instructions (main image + the overlay the race load put in). 
 *
 * ROM=<list> replaces the listed ROM addresses by their ORIGINAL ROM code run in
 * mipsi on the same memory (rt/pp_fallback_rom.c built as pp_rom_unported_call,
 * the oracle's fallback; callees of a ROM function stay ROM code). Entries are
 * hex addresses with an optional ":sig" (default "": no arguments;
 * "i", "ii", "iii" pass a0.. through), comma separated, e.g.
 *   ROM=800C5644:iii,800CF69C,800E543C:ii
 * A run with ROM=... whose positions equal the run without it shows that the
 * production ports of those functions (and their subtrees) are what the ROM
 * does on these states. NOOP=<hex>[,<hex>..] (control only) replaces those
 * addresses by a function that does nothing (e.g. NOOP=800CF69C: no car-reset
 * check, the state of the tree references/car-physics.md measured). Build + run:
 * tools/gate/walls_rom.sh. */
#include "gcb.h"
#include "pp_rt.h"
#include "mipsi.h"
#include "core.h"
#include <zlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

PPRet pp_rom_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);

#define NROM 16
static u32 rom_addr[NROM];
static char rom_sig[NROM][16];
static char rom_name[NROM][32];
static PPPortInfo rom_info[NROM];
static long rom_calls[NROM];
#define R(i) static PPRet rom##i(const PPArg *a) { rom_calls[i]++; return pp_rom_unported_call(rom_addr[i], rom_sig[i], rom_name[i], (int)strlen(rom_sig[i]), a); }
R(0)R(1)R(2)R(3)R(4)R(5)R(6)R(7)R(8)R(9)R(10)R(11)R(12)R(13)R(14)R(15)
static PPRet noop(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; return r; }
static PPPortInfo noop_info[NROM];
static PPRet (*rom_fn[NROM])(const PPArg *) = { rom0,rom1,rom2,rom3,rom4,rom5,rom6,rom7,rom8,rom9,rom10,rom11,rom12,rom13,rom14,rom15 };

int main(int argc, char **argv)
{
    const char *res = argc > 1 ? argv[1] : "Rush2049-Mac/Resources";
    const char *only = getenv("ONLY");
    int every = getenv("EVERY") ? atoi(getenv("EVERY")) : 20;
    { u8 *buf = calloc(1, MIPSI_MEM_SIZE); gc_rdram = buf; pp_scratch = buf + 0x800000; mipsi_mem = buf; }
    gcb_init();
    int nres = gcb_resources_init(res);
    printf("resources %s: %d ranges\n", res, nres);
    int nrom = 0;
    if (getenv("ROM")) {
        char tmp[512]; snprintf(tmp, sizeof tmp, "%s", getenv("ROM"));
        for (char *tok = strtok(tmp, ","); tok && nrom < NROM; tok = strtok(NULL, ",")) {
            char *c = strchr(tok, ':');
            snprintf(rom_sig[nrom], sizeof rom_sig[nrom], "%s", c ? c + 1 : "");
            if (c) *c = 0;
            rom_addr[nrom] = (u32)strtoul(tok, NULL, 16);
            snprintf(rom_name[nrom], sizeof rom_name[nrom], "ROM_%08X", rom_addr[nrom]);
            rom_info[nrom] = (PPPortInfo){ rom_name[nrom], rom_addr[nrom], rom_sig[nrom], 'i', 32, rom_fn[nrom], 'h' };
            nrom++;
        }
    }
    int nnoop = 0;
    if (getenv("NOOP")) {
        char tmp[512]; snprintf(tmp, sizeof tmp, "%s", getenv("NOOP"));
        for (char *tok = strtok(tmp, ","); tok && nnoop < NROM; tok = strtok(NULL, ","))
            noop_info[nnoop++] = (PPPortInfo){ "NOOP(control)", (u32)strtoul(tok, NULL, 16), "", 'v', 32, noop, 'h' };
    }
    static const char *v[5] = { "battle1", "battle4", "obstacle1", "stunt1", "track2" };
    static const int vidx[5] = { 6, 9, 18, 14, 1 };
    static const int after[5] = { 0, 0, 0, 200, 0 }, sx[5] = { 0, 0, 0, 50, 0 };
    const char *capdir = getenv("CAPDIR");
    for (int k = 0; k < 5; k++) {
        if (only && strcmp(only, v[k])) continue;
        GcbStandaloneReq rq; gcb_standalone_venue(vidx[k], 0, &rq);
        GcbStandaloneInfo in;
        if (gcb_standalone_start(res, &rq, &in) != 0) { printf("%s: standalone start failed: %s\n", v[k], in.error); return 2; }
        if (nrom) {   /* the ROM's code bytes for mipsi (dev oracle only) */
            char p[1024]; snprintf(p, sizeof p, "%s/v%02d_grid.bin.gz", capdir ? capdir : "dumps/standalone/emu", vidx[k]);
            gzFile f = gzopen(p, "rb");
            static u8 cap[8u << 20];
            if (!f || gzread(f, cap, sizeof cap) != (int)sizeof cap) { printf("%s: no capture %s\n", v[k], p); return 2; }
            gzclose(f);
            int n = 0; const GcResEntry *e = gc_res_entries(&n); long copied = 0;
            for (int i = 0; i < n; i++)
                if ((!strcmp(e[i].kind, "text") || !strcmp(e[i].kind, "ucode")) && e[i].vram >= 0x80000000u) {
                    const char *img = e[i].image;
                    int ovl_a = !strcmp(img, "ovl_a"), ovl_b = !strcmp(img, "ovl_b");
                    /* the overlay window holds the battle-HUD overlay in battle (mode 6), the front end otherwise */
                    if ((ovl_a || ovl_b) && (ovl_b != (vidx[k] >= 6 && vidx[k] <= 13))) continue;
                    if (strncmp(img, "ovl", 3) && strcmp(img, "boot") && strcmp(img, "gamecode")) continue;
                    memcpy(gc_rdram + (e[i].vram - 0x80000000u), cap + (e[i].vram - 0x80000000u), e[i].size); copied += e[i].size;
                }
            printf("%s: %ld code bytes from %s\n", v[k], copied, p);
        }
        for (int i = 0; i < nrom; i++) pp_hand_add(&rom_info[i]);
        for (int i = 0; i < nnoop; i++) pp_hand_add(&noop_info[i]);   /* after the load: wins over every lane */
        int pc = gcb_player_car();
        long f0 = gcb_fault_count();
        for (int t = 0; t < 900; t++) {
            gcb_set_pad(0, 0x8000, (int8_t)(t >= after[k] ? sx[k] : 0), 0);
            gcb_step(GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI);
            GcbCar c; gcb_car(pc, &c);
            if ((every > 0 && t % every == 0) || t == 880)
                printf("%-9s t=%4d pos %10.4f %9.4f %10.4f v %8.3f faults %ld\n", v[k], t, c.pos[0], c.pos[1], c.pos[2], c.speed, gcb_fault_count() - f0);
        }
    }
    for (int i = 0; i < nrom; i++) printf("ROM %08X calls %ld\n", rom_addr[i], rom_calls[i]);
    printf("faults %ld last: %s\n", gcb_fault_count(), gcb_last_fault());
    return 0;
}
