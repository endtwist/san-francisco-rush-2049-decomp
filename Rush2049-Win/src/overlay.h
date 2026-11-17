/* Rush2049-Win/src/overlay.h — label overlay (port of UI/MenuOverlay.swift +
 * UI/ROMFont.swift, batch 12). The game draws everything itself (start-up
 * screens, menus, race HUD: the live renderer draws its frames); the host only
 * labels the frame at the bottom: renderer, audio path and a debug line.
 * Presentation only. */
#ifndef RUSH_OVERLAY_H
#define RUSH_OVERLAY_H

typedef struct {
    const char *audioLabel;
    char debugLine[512];
    char hleLabel[512];             /* empty: "HLE: renderer unavailable" */
} UIState;

/* ROM font (resources ui/font_*.png + font_metrics.json) */
int   romfont_load(void);                           /* 0 ok */
float romfont_width(const char *s, int small);      /* font pixels, unscaled */

/* GL context current. */
int  overlay_init(void);
/* draw the labels for `ui` over the current framebuffer (W x H pixels); nothing
 * while the labels are off */
void overlay_draw(const UIState *ui, int W, int H);
/* The labels are a developer aid (renderer stats, audio path, boot debug line), off by
 * default (references/input-and-controls.md bug 2): RUSH_DEBUG_OVERLAY=1 starts with them on, F3 toggles them. */
int  overlay_visible(void);
void overlay_toggle(void);

#endif
