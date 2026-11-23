/* tools/gate/gcb_drive.h — the start and the stepping of the headless bridge tools (tools/gate, tools/xtrack, game/physics/test/tools).
 *
 * The game starts from its own code: the menus are driven by pad presses (gcb_boot_quickstart) up to the race load of a venue and car, then the host
 * pads are read. One VI field is one gcb_boot_tick, which this header waits for (the boot runs on its own thread). One boot per process.
 * Venue index: 0-5 TRACK 1-6, 6-13 BATTLE 1-8, 14-17 STUNT 1-4, 18 OBSTACLE 1. Game state bits (gcb_game_state): 0x200000 first race frame,
 * 0x400000 GO. Not game code. */
#ifndef GCB_DRIVE_H
#define GCB_DRIVE_H
#include "gcb.h"
#include <stdio.h>
#include <unistd.h>

#define GD_STATE_RACE_FRAME 0x00200000u
#define GD_STATE_GO         0x00400000u

/* grant n VI fields, waiting until the boot thread has run each */
static void gd_tick(int n)
{
    GcbBootInfo bi;
    while (n-- > 0) {
        long granted = gcb_boot_tick();
        do { usleep(200); gcb_boot_info(&bi); } while (bi.running && (long)bi.field < granted);
    }
}

/* init, serve the cartridge reads from the resources folder, start the boot with the quick start of venue / car; 0 = started */
static int gd_open(const char *res, int venue, int car)
{
    gcb_init();
    if (gcb_resources_init(res) < 0) { fprintf(stderr, "no resources folder %s\n", res ? res : "(null)"); return -1; }
    gcb_boot_quickstart(venue, car);
    return gcb_boot_start(res);
}

/* tick until the game state has all bits of `bits` (gcb_game_state), at most max_fields; returns the fields run, -1 on timeout or a dead boot */
static int gd_run_until_state(uint32_t bits, int max_fields)
{
    GcbBootInfo bi;
    for (int f = 0; f < max_fields; f++) {
        gd_tick(1);
        gcb_boot_info(&bi);
        if (!bi.running) return -1;
        if ((bi.state & bits) == bits) return f + 1;
    }
    return -1;
}
#endif
