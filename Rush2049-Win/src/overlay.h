/* Rush2049-Win/src/overlay.h — UI overlay (port of UI/MenuOverlay.swift +
 * UI/ROMFont.swift): ROM font, front-end screens, race HUD, results, drawn
 * with OpenGL over the 3D frame. Presentation only. */
#ifndef RUSH_OVERLAY_H
#define RUSH_OVERLAY_H
#include "gcb.h"

typedef enum { UI_TITLE, UI_MAINMENU, UI_MODESELECT, UI_CARSELECT, UI_TRACKSELECT, UI_RACE, UI_RESULTS } UIScreen;

typedef struct { float x, y; int me; } UIDot;

typedef struct {
    UIScreen screen;
    const char *audioLabel;
    int menuIndex;
    int racing;
    int lap, totalLaps, position, totalCars;
    float raceTime;
    int finished, finishPosition;
    float finishTime;
    char trackName[32], carName[32];
    /* gamecore HUD (docs/061): ROM HUD callbacks' recorded text calls, ROM minimap raster, car dots */
    GcbText hudText[64];
    int nHudText;
    int minimapSize;                /* 0 = none */
    unsigned char minimap[128 * 128];
    UIDot dots[8];
    int nDots;
    char venueKind[16];
    char debugLine[512];
    char hleLabel[512];             /* non-empty: the HLE renderer (game DL) is on screen */
    /* list screens (car / track debug selector, mode list) */
    const char *items[32];
    int nItems;
    int itemEnabled[32];
} UIState;

/* ROM font (resources ui/font_*.png + font_metrics.json) */
int   romfont_load(void);                           /* 0 ok */
float romfont_width(const char *s, int small);      /* font pixels, unscaled */
float romfont_char_width(int ch, int small);        /* advance of one char (gcb_set_char_widths) */

/* GL context current. */
int  overlay_init(void);
/* draw the overlay for `ui` over the current framebuffer (W x H pixels) */
void overlay_draw(const UIState *ui, int W, int H);

#endif
