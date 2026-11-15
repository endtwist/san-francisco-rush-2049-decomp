/* ============================================================================
 * gamecore/hud/hud.h — Rush 2049 in-race HUD (hand decomp, T1/T2).
 *
 * The race HUD is a table of elements (ROM defs @ 0x80114C54, 0x24 bytes;
 * runtime objects @ 0x80146210 + k*0x40) each with a per-frame callback.
 * Decompiled here (docs/049-hud-minimap-input.md):
 *   0x800EF8F4 hud_speedo_digits   speed "028" + MPH/KPH label   (text calls)
 *   0x8010761C hud_elapsed_time    "MM:SS.hh" race clock          (text calls)
 *   0x80109468 hud_minimap_raster  MAP_LG: street-network points rasterised
 *                                  into the element's 64x64 4-bit texture
 *
 * Text output goes through the game's text system (set_font 0x800B4200,
 * char_width 0x800BDDFC, set_color 0x800B74A0, draw_text 0x800B71D4, ...),
 * which is NOT decompiled here: callers supply a HudTextSink. The host renders
 * the recorded draw_text calls with the ROM font (Rush2049-Mac ROMFont.swift,
 * doc 036). Validation: gamecore/hud/test.sh (exec-breakpoint traces of every
 * text-system call + RDRAM texture compare).
 * ==========================================================================*/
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
