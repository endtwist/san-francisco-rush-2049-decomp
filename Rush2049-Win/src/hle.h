/* Rush2049-Win/src/hle.h — HLE display path (port of the Mac app's HLEView +
 * Sources/RenderHLE): the game's own frame display list, interpreted by
 * game/render (gcb_hle_* in GameCoreBridge), drawn with OpenGL 3.3.
 * Presentation only; no game logic. */
#ifndef RUSH_HLE_H
#define RUSH_HLE_H

typedef struct HleView HleView;

/* GL context must be current. NULL if the shaders cannot be built. */
HleView *hle_create(void);
void hle_destroy(HleView *h);

/* Once per display frame, main thread, before hle_draw: probe the gfx task
 * the game's scheduler started (gcb_hle_probe, every frame) and, on a new
 * content hash, build the frame off the main thread (gcb_hle_snapshot ->
 * gcb_hle_build_ex on a worker thread). A finished build is picked up here.
 * After hle_latch: build the latched frame here, on the main thread. */
void hle_update(HleView *h, int frame_no);

/* Fixed-step runs: called while the game thread waits at the retrace of the
 * field the app granted last (between gcb_boot_wait_field and gcb_boot_tick):
 * latch the newest gfx task started before that retrace; from then on
 * hle_update builds each latched frame synchronously. */
void hle_latch(HleView *h);

/* Draw the newest built frame into the current framebuffer (width x height
 * pixels; the caller has cleared colour + depth). has_tick/present_tick: gcb
 * ticks + accumulator fraction at this refresh for draw-time interpolation
 * (has_tick = 0: no blend). */
void hle_draw(HleView *h, int width, int height, int has_tick, double present_tick);

/* draw-time interpolation switch (F6 in the quick start; RUSH_HLE_INTERP=0 starts it off) */
void hle_set_interp(HleView *h, int on);
int  hle_interp(const HleView *h);
/* blend factor of the last hle_draw (1 = newest frame, no blend) */
double hle_last_factor(const HleView *h);

/* one-line status for the overlay ("HLE: task ..., N draws, ... - BOOT: ...") */
const char *hle_label(HleView *h);

#endif
