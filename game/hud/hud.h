/*
 * hud — declarations and RDRAM layout of the race HUD.
 *
 * The HUD is a table of elements (definitions at 0x80114C54, 0x24 bytes each; runtime objects at 0x80146210 + 0x40 * k), each with a per-frame
 * callback. This header gives the RDRAM addresses the HUD reads (speed, clock, minimap bounds and positions, player counts), the object field
 * offsets, the HudTextSink interface to the text system, and the prototypes of hud_speedo_digits, hud_elapsed_time, hud_minimap_raster and the
 * helpers hud_speed_digits and hud_clock_chars.
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_HUD_H
#define GAMECORE_HUD_H
#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- RDRAM addresses ---------------------------------------------------- */
#define HUD_A_JUSTIFY      0x80118E20u /* s32 text justification (1 = centre) */
#define HUD_A_JUSTIFY_V    0x80118E24u /* s32 */
#define HUD_A_NPLAYERS     0x80151AD0u /* s16 screen/player count */
#define HUD_A_SPEEDO_ON    0x8015F72Cu /* s8 */
#define HUD_A_METRIC       0x801613AAu /* s8 KPH */
#define HUD_A_SPEED_K      0x801245ACu /* f32 game_car.F8>>2 -> MPH */
#define HUD_A_SPEED_KPH    0x801245B0u /* f32 MPH -> KPH */
#define HUD_A_SPEEDO_POS   0x80115A48u /* s32 {x,y}[nplayers*4 + i] (row = 0x20 bytes) */
#define HUD_A_LANG_STRS    0x8017A4E4u /* u32 ptr; +0x328 "MPH", +0x32C "KPH" */
#define HUD_A_CARS         0x8014A250u /* stride 0x808 */
#define HUD_A_GAME_CAR     0x80152818u /* stride 0x3B8; +0xF8 s16 speed<<2, +0xEF s8 */
#define HUD_A_GSTATE       0x801174B4u
#define HUD_A_CLOCK_ON     0x8015723Cu /* s8 */
#define HUD_A_RACE_TIME    0x801543CCu /* f32 seconds */
#define HUD_A_CLOCK_POS    0x80115C80u /* s32 {x,y}[nplayers] */
#define HUD_A_MAP_SIZE     0x801161C4u /* s32 minimap texture size (from element +0x14) */
#define HUD_A_MAP_POS      0x801160A0u /* s32 {x,y}[nplayers] centre */
#define HUD_A_MAP_ENABLE   0x80156BDCu /* s8 track-map option */
#define HUD_A_MAP_MAX      0x801407B4u /* s16 x, +4 z (street-network bounds) */
#define HUD_A_MAP_MIN      0x801407D4u /* s16 x, +4 z */
#define HUD_A_MAP_NET      0x801407F0u /* {u16 count; u32 pts(6-byte s16 x,y,z); u8 nsect; u32 sects} */
#define HUD_A_MIRROR       0x80140A04u /* s8 mirror-track flag */

/* HUD element object (runtime record + 0x10), fields used here */
#define HUD_OBJ_SPRITE   0x08 /* u32 sprite ptr; sprite +0x18 = texture data */
#define HUD_OBJ_X        0x0E /* s16 */
#define HUD_OBJ_Y        0x10 /* s16 */
#define HUD_OBJ_SIZE     0x14 /* s16 */
#define HUD_OBJ_HIDDEN   0x1A /* s8 */
#define HUD_OBJ_FLAGS    0x2C /* u32, bit 0x10 = redraw texture */

/* Text-system interface (functions outside this module). */
typedef struct HudTextSink {
    void* user;
    s32  (*set_font)(void* u, s32 id);            /* 0x800B4200 (font id in s2), returns old */
    s32  (*char_width)(void* u, s32 ch);          /* 0x800BDDFC */
    void (*font_hdr23)(void* u, u8* b2, u8* b3);  /* 0x800B3D18 + [0x801497F0]+2/+3 */
    s32  (*set_spacing)(void* u, s32 v);          /* 0x800B41C0, returns old */
    void (*set_color)(void* u, s32 c);            /* 0x800B74A0 */
    void (*draw_text)(void* u, s16 x, s16 y, const char* s); /* 0x800B71D4 */
    void (*set_depth)(void* u, f32 v);            /* 0x800B65B4 */
} HudTextSink;

s32 hud_speedo_digits(u32 obj, const HudTextSink* t);   /* 0x800EF8F4 */
s32 hud_elapsed_time(u32 obj, const HudTextSink* t);    /* 0x8010761C */
s32 hud_minimap_raster(u32 obj);                         /* 0x80109468 */

/* Pure helpers (exposed for the host / tests) */
void hud_speed_digits(f32 v, char out[3]);               /* body of 0x800EF8F4 */
void hud_clock_chars(f32 seconds, char out[9]);          /* body of 0x8010761C */

#ifdef __cplusplus
}
#endif
#endif
