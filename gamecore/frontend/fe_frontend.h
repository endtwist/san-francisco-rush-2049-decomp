/* ============================================================================
 * gamecore/frontend — app-facing API (what Rush2049-Mac calls).
 *
 * The front end runs the ROM's own state machine on the RDRAM mirror:
 *   fe_frontend_frame()  = 0x800FD464 (front-end frame function: state change
 *                          0x800CA3B4 + dispatcher 0x800FD238 + handlers),
 *   fe_frontend_draw()   = the screen-element walk of the UI frame driver
 *                          0x800A04C4 (element list 0x80140BF0, count
 *                          0x801613AC): each active element's draw callback
 *                          runs and its text-helper calls become FeUiCmd.
 * Only functions on the validated allowlist (fe_frontend.c) execute; every
 * other ROM call is a loud STUB through fe_ext.
 *
 * Boot is not decompiled yet: the mirror starts from an emulator RDRAM
 * snapshot of a menu screen (fixtures/NAME.bin.gz).
 * ==========================================================================*/
#ifndef FE_FRONTEND_H
#define FE_FRONTEND_H
#include "fe_ram.h"

typedef enum {
    FE_UI_TEXT = 1,        /* draw_text(x, y, str) with the current font/colour */
    FE_UI_UNDERLINE = 2,   /* draw_underline(colour_a, colour_b) */
    FE_UI_FRAME = 3,       /* ui_text_frame_begin(f) */
} FeUiType;

typedef struct FeUiCmd {
    u8  type;
    u8  font;              /* set_font_size code (13 big, 10 small) */
    u8  color;             /* set_text_color code (1 white, 0xA sub, 0x16 gold, ...) or 0xFF = rgba */
    u8  rgba[4];           /* set_text_rgba value when color == 0xFF */
    s16 x, y;              /* N64 UI space (320x240), glyph top-left */
    f32 fade;              /* last ui_fade argument (-1 = opaque) */
    u32 arg0, arg1;        /* underline colours / raw args */
    char text[48];         /* copied from RDRAM (ROM string table or sprintf buffer) */
} FeUiCmd;

int  fe_frontend_init_from_dump(const char *path);   /* 8 MB RDRAM, auto de-swap */
void fe_frontend_set_input(u32 edge_bits);           /* controller edge word: A=1, B=4, UP=0x400, DOWN=0x800 */
/* returns 0x800FD464's v0: 1 = the frame was rendered (state == next after the
 * handlers), 0 = a state change is pending; the ROM main loop (0x80002514)
 * then calls the frame function again at once, without waiting for a VI. */
int  fe_frontend_frame(void);
u32  fe_frontend_state(void);                         /* 0x801174B4 */
u32  fe_frontend_game_mode(void);                     /* 0x8014A110 (set by SELECT MODE) */
int  fe_frontend_draw(FeUiCmd *out, int max);         /* returns command count */
/* allowlist of ROM functions that run natively/translated in the app */
int  fe_frontend_allowed(u32 addr);

#endif
