/* ============================================================================
 * Rush 2049 front-end — DECOMPILED MAIN-MENU DRAW (0x803ADDA8, ovl1)
 *
 * Ported 1:1 from ROM disassembly (frontend_module.bin). Emits a draw-command
 * list that the Swift layer renders with the ROM font. Only memory access is
 * redirected through the FE RAM model; all positions, colors, animation
 * gating, and string indices come from the ROM code + live RDRAM state.
 *
 * Helpers ported:
 *   - transform_800A61B0   (3x3 matrix-vector, gfx @ 0x80150B70)
 *   - title_pos_calc_800A6244 (3D node -> screen x,y; screen rec @ 0x8017A510)
 *   - set_text_origin_800B71A0 semantics = x - width/2 (Swift applies)
 *   - item_active_8038F744 (byte table @ 0x803B65E4, overrides)
 *   - draw_underline colors @ 0x801146BC/0x801146C0
 * Draw calls (text/underline/quad) become FeCmd records.
 * ==========================================================================*/
#include "fe_port.h"
#include <string.h>

/* ---- draw command list ---- */
#define FE_MAX_CMDS 96
typedef struct {
    u8  type;        /* 0=text 1=underline 2=quad */
    u8  color;       /* ROM color code (0,1,3,0x16) */
    u8  font;        /* ROM font size code (13 big / 10 small) */
    u8  centered;    /* apply x - width/2 (set_text_origin) */
    s16 x, y;        /* N64 screen coords (320x240 space) */
    s32 str_idx;     /* string table index, or -1 */
    u8  digit;       /* for player-count numbers: '0'..'4', else 0 */
    float alpha;     /* fade multiplier from ui_fade */
    u32 quad_arg;    /* draw_quad 3rd arg */
} FeCmd;

static FeCmd fe_cmds[FE_MAX_CMDS];
static char fe_title_buf[32];
static int fe_cmd_count;
static float fe_text_alpha = 1.0f;      /* ui_fade state */
static u8    fe_text_color = 1;          /* set_text_color state */
static u8    fe_font_size  = 13;         /* set_font_size state */

void fe_reset_cmds(void) { fe_cmd_count = 0; fe_text_alpha = 1.0f; }

int  fe_get_cmd_count(void) { return fe_cmd_count; }

int fe_get_cmd(int i, int* type, int* color, int* font, int* centered,
              short* x, short* y, int* str_idx, unsigned char* digit,
              float* alpha, unsigned int* quad_arg)
{
    if (i < 0 || i >= fe_cmd_count) return 0;
    FeCmd* c = &fe_cmds[i];
    *type = c->type; *color = c->color; *font = c->font; *centered = c->centered;
    *x = c->x; *y = c->y; *str_idx = c->str_idx; *digit = c->digit;
    *alpha = c->alpha; *quad_arg = c->quad_arg;
    return 1;
}

static void emit(u8 type, s16 x, s16 y, s32 str_idx, u8 digit, u32 quad_arg)
{
    if (fe_cmd_count >= FE_MAX_CMDS) return;
    FeCmd* c = &fe_cmds[fe_cmd_count++];
    c->type = type; c->x = x; c->y = y; c->str_idx = str_idx; c->digit = digit;
    c->quad_arg = quad_arg;
    c->color = fe_text_color; c->font = fe_font_size;
    c->centered = 0; c->alpha = fe_text_alpha;
}

/* ---- FE float read (big-endian) ---- */
static float fe_f32(u32 a) {
    u32 v = FE32(a);
    float f; memcpy(&f, &v, 4);
    return f;
}

/* ---- transform_800A61B0: out = M * v (M = gfx state 3x3 rows at +0x00..0x20) ---- */
static void fe_transform(const float v[3], float out[3], u32 gfx)
{
    out[0] = v[0]*fe_f32(gfx+0x00) + v[1]*fe_f32(gfx+0x04) + v[2]*fe_f32(gfx+0x08);
    out[1] = v[0]*fe_f32(gfx+0x0C) + v[1]*fe_f32(gfx+0x10) + v[2]*fe_f32(gfx+0x14);
    out[2] = v[0]*fe_f32(gfx+0x18) + v[1]*fe_f32(gfx+0x1C) + v[2]*fe_f32(gfx+0x20);
}

/* ---- title_pos_calc 0x800A6244 ---- */
static void fe_title_pos_calc(int screen_idx, u32 node, s16* outX, s16* outY)
{
    u32 gfx = 0x80150B70UL;                    /* gfx_state_80150B70 */
    float v[3], t[3];
    v[0] = fe_f32(node + 0) - fe_f32(gfx + 0x24);
    v[1] = fe_f32(node + 4) - fe_f32(gfx + 0x28);
    v[2] = fe_f32(node + 8) - fe_f32(gfx + 0x2C);
    fe_transform(v, t, gfx);
    float w = t[2];
    if (w < 2.5f) w = 2.5f;                    /* 0x4020 */
    float inv = 1.0f / w;
    u32 scr = 0x8017A510UL + (u32)screen_idx * 0x48;
    float x = (t[0] * inv) * fe_f32(scr + 0x1C) * fe_f32(scr + 0x24) + fe_f32(scr + 0x2C);
    float y = fe_f32(scr + 0x30) - (t[1] * inv) * fe_f32(scr + 0x20) * fe_f32(scr + 0x28);
    /* s16 clamps: [-32768, 32767] */
    if (x < -32768.0f) x = -32768.0f;
    if (x > 32767.0f)  x = 32767.0f;
    if (y < -32768.0f) y = -32768.0f;
    if (y > 32767.0f)  y = 32767.0f;
    *outX = (s16)(int)x;
    *outY = (s16)(int)y;
}

/* ---- item_active 0x8038F744 (main menu) ---- */
static s32 fe_mainmenu_item_active(s32 i)
{
    s32 v = (int8_t)FE8(0x803B65E4UL + (u32)i);
    if (i == 7) {
        u32 flags = FE32(0x80156944UL);
        if ((flags & 0x100) == 0) v = 0;
    }
    if (0x803B65E4UL + (u32)i == 0x803B65EAUL)     /* i == 6 */
        v = (int8_t)FE8(0x801164A1UL);
    return v;
}

/* ---- ui_fade 0x800ED66C (records the fade factor for subsequent text) ---- */
static void fe_ui_fade(float f) { fe_text_alpha = f; }
static void fe_set_text_color(u32 c) { fe_text_color = (u8)c; }
static void fe_set_font_size(u32 s) { fe_font_size = (u8)s; }

/* ============================================================================
 * menu_draw_main_menu — 0x803ADDA8 (ovl1), decompiled 1:1.
 * ==========================================================================*/
void fe_draw_main_menu(void)
{
    s16 x, y;
    u32 ui_ctx = 0x8017A4E0UL;
    u32 gfx = 0x80150B70UL;

    fe_reset_cmds();

    /* prologue: ui_text_frame_begin, ui_calc(0,1) — no draw effect */

    /* title_pos_calc(0, 0x803B68D4, gfx, 0, &out) */
    fe_title_pos_calc(0, 0x803B68D4UL, &x, &y);
    fe_set_font_size(13);                          /* set_font_size(0xD) */
    fe_set_text_color(1);                          /* set_text_color(1)  */

    /* title string: *(*(ui_ctx+4) + 0x9C), centered by set_text_origin.
     * The title pointer is not in the string-pointer table (it sits inline in
     * the string data), so we copy it out directly: str_idx -2 = fe_title_str. */
    {
        u32 scr_obj = FE32(ui_ctx + 4);
        u32 tptr = FE32(scr_obj + 0x9C);
        for (int k = 0; k < 31; k++) {
            fe_title_buf[k] = (char)FE8(tptr + (u32)k);
            if (!fe_title_buf[k]) break;
        }
        fe_title_buf[31] = 0;
        if (fe_cmd_count < FE_MAX_CMDS) {
            FeCmd* c = &fe_cmds[fe_cmd_count++];
            c->type = 0; c->x = x; c->y = y; c->str_idx = -2; c->digit = 0;
            c->color = 1; c->font = 13; c->centered = 1; c->alpha = 1.0f;
            c->quad_arg = 0;
        }
    }

    fe_set_font_size(10);                          /* set_font_size(0xA) */

    /* fade constants */
    float c_f30 = fe_f32(0x803B99C0UL);
    float c_f28 = fe_f32(0x803B99C4UL);
    float c_f26 = fe_f32(0x803B99C8UL);
    float c_f24 = fe_f32(0x803B99CCUL);
    float c_ul  = fe_f32(0x803B99D0UL);             /* underline gate */

    for (int i = 0; i < 10; i++) {                   /* 0xA items */
        if (!fe_mainmenu_item_active(i)) continue;

        /* item anim record @ 0x803B6610 + i*0x3C */
        u32 rec = 0x803B6610UL + (u32)i * 0x3C;
        float timer = fe_f32(rec + 0x08);

        /* fade logic (0x803ADEE0..0x803ADF3C).
         * bc1fl at 0x803ADEE8: if !(f24 < timer) jump straight to the f28 test;
         * if (f24 < timer) then (timer < f26) skips the item. */
        if (c_f24 < timer) {
            if (timer < c_f26) continue;                 /* still hidden */
        }
        if (c_f28 < timer) {
            if (timer < c_f30) fe_ui_fade(128.0f);       /* 0x4300 */
            else              fe_ui_fade(-1.0f);
        } else fe_ui_fade(-1.0f);

        /* underline + item colors (0x803ADF40..0x803ADFB0).
         * ROM calls draw_underline before this item's pos calc (it uses the
         * persistent text-origin state); we attach it to the item row. */
        u32 col_a = FE32(0x801146BCUL);              /* 0xE0E000FF */
        u32 col_b = FE32(0x801146C0UL);              /* 0x000000FF */

        /* item position: title_pos_calc(0, rec+0x30) then x - 0x23 */
        fe_title_pos_calc(0, rec + 0x30, &x, &y);
        x = (s16)(x - 0x23);

        emit(1, x, (s16)(y + 14), -1, 0, col_a);      /* underline under row */
        if (timer < c_ul) {
            /* set RGBA(0xE0,0xE0,0xE0,0xFF) — text stays code-set */
            fe_set_text_color(1);
        } else {
            fe_set_text_color(0x16);                 /* gold */
        }

        /* string: strtab[ *(u16*)(menu_def + 0x28) + i ] */
        u32 menu_def = FE32(ui_ctx + 0x0C);
        u32 strtab = FE32(ui_ctx + 0x10);
        u32 first = FE16(menu_def + 0x28);           /* 167 */
        emit(0, x, y, (s32)(first + i), 0, 0);

        /* PLAYERS sub-selector (item 0 only) */
        if (i == 0) {
            s16 sx, sy;
            fe_title_pos_calc(0, 0x803B6898UL, &sx, &sy);
            sx = (s16)(sx - 0x12);                     /* -18 */
            u32 flag = FE32(0x803B6A68UL);
            u32 count = FE32(0x803B6A6CUL);           /* 4 */
            s16 player = (s16)FE16(0x8014A108UL);      /* selected count */
            s16 xx = sx;
            for (int j = 0; j < 4; j++) {
                emit(2, xx, sy, -1, 0, (u32)(j + 1));  /* draw_quad(desc, j+1) */
                if (flag != 0) {
                    if ((u32)j < count) fe_set_text_color(0);
                    else               fe_set_text_color(3);
                } else {
                    if ((u32)j < count) {
                        if (j + 1 == player) fe_set_text_color(0x16);
                        else                fe_set_text_color(0);
                    } else fe_set_text_color(3);
                }
                /* number text, centered (set_text_origin semantics) */
                if (fe_cmd_count < FE_MAX_CMDS) {
                    FeCmd* c = &fe_cmds[fe_cmd_count++];
                    c->type = 0; c->x = xx; c->y = sy; c->str_idx = -1;
                    c->digit = (u8)('1' + j);
                    c->color = fe_text_color; c->font = 10;
                    c->centered = 1; c->alpha = fe_text_alpha; c->quad_arg = 0;
                }
                xx = (s16)(xx + 0x10);                /* +16 */
            }
        }
    }

    /* epilogue: fade(-1), ui_calc(0,3), underline, frame end */
    fe_ui_fade(-1.0f);
}

const char* fe_title_str(void) { return fe_title_buf; }

/* string-table lookup for the Swift layer */
const char* fe_str(int idx)
{
    u32 strtab = FE32(0x8017A4E0UL + 0x10);
    if (idx < 0 || idx >= 374) return "";
    const char* p = (const char*)fe_ptr(FE32(strtab + (u32)idx * 4));
    return p ? p : "";
}
