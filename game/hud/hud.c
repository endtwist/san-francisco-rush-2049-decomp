/*
 * hud — hand-written versions of three race-HUD callbacks.
 *
 * hud_speedo_digits draws the speed as three digits plus the MPH or KPH label; hud_elapsed_time draws the race clock as MM:SS.hh; hud_minimap_raster
 * rasterises the street-network points into the element's 64x64 4-bit minimap texture. Text goes through a HudTextSink supplied by the caller;
 * hud_speed_digits and hud_clock_chars are the pure formatting helpers. All run on the RDRAM mirror.
 *
 * ROM: 0x800EF8F4 (1460 bytes)  hud_speedo_digits
 * ROM: 0x8010761C (1232 bytes)  hud_elapsed_time
 * ROM: 0x80109468 (1528 bytes)  hud_minimap_raster
 */
#include "hud.h"

/* MIPS div: quotient truncates toward zero (same as C99 '/') */
static s32 half(s32 v) { return v / 2; }

/* ---- 0x800EF8F4 hud_speedo_digits -------------------------------------- */
void hud_speed_digits(f32 v, char out[3])
{
    s32 h = (s32)(v / 100.0f);
    s32 t = (s32)(v / 10.0f);
    s32 o = (s32)v;
    out[0] = (char)(h % 10 + '0');
    out[1] = (char)(t % 10 + '0');
    out[2] = (char)(o % 10 + '0');
}

s32 hud_speedo_digits(u32 obj, const HudTextSink* t)
{
    (void)obj;
    if (gc_rs8(HUD_A_SPEEDO_ON) == 0) return 1;
    t->set_depth(t->user, 0.0f);
    gc_w32(HUD_A_JUSTIFY_V, 3);
    gc_w32(HUD_A_JUSTIFY, 1);
    /* osRecvMesg/osSendMesg(0x801461D0) text mutex around each set_font: host no-op */
    s32 font = gc_rs16(HUD_A_NPLAYERS) == 1 ? 4 : 1;
    t->set_font(t->user, font);
    s32 adv = t->char_width(t->user, '8') + 1;
    for (s32 i = 0; i < gc_rs16(HUD_A_NPLAYERS); i++) {
        u32 car = HUD_A_CARS + (u32)i * 0x808u;
        u32 gc = HUD_A_GAME_CAR + (u32)gc_rs16(car + 0x7C6) * 0x3B8u;
        if (gc_rs8(gc + 0xEF) == 1) continue;
        /* NB: the speed is read from game_car[i] (player index), not game_car[car+0x7C6] */
        f32 v = (f32)(gc_rs16(HUD_A_GAME_CAR + (u32)i * 0x3B8u + 0xF8) >> 2) * gc_rf32(HUD_A_SPEED_K);
        if (gc_rs8(HUD_A_METRIC) != 0) v = v * gc_rf32(HUD_A_SPEED_KPH);
        if (v < 0.0f) v = -v;
        u32 pos = HUD_A_SPEEDO_POS + (u32)gc_rs16(HUD_A_NPLAYERS) * 0x20u + (u32)i * 8u;
        s32 x = gc_rs32(pos) - adv;
        s32 y = gc_rs32(pos + 4);
        char buf[3];
        hud_speed_digits(v, buf);
        t->set_font(t->user, gc_rs16(HUD_A_NPLAYERS) == 1 ? 4 : 1);
        for (s32 k = 0; k < 3; k++) {
            char s[2] = { 0, 0 };
            u8 c = (u8)buf[k];
            if (c != ':' && c != '.') {
                s[0] = '8';
                t->set_color(t->user, 0);
                t->draw_text(t->user, (s16)x, (s16)y, s);   /* unlit segment "8" */
            }
            s[0] = (char)c;
            t->set_color(t->user, 0xE);
            t->draw_text(t->user, (s16)x, (s16)y, s);
            x += adv;
        }
        s32 lx = gc_rs32(HUD_A_SPEEDO_POS + (u32)gc_rs16(HUD_A_NPLAYERS) * 0x20u + (u32)i * 8u);
        u8 b2, b3;
        t->font_hdr23(t->user, &b2, &b3);
        y = y + (s16)(b3 + b2) - 4;
        t->set_font(t->user, 0xC);
        u32 strs = gc_r32(HUD_A_LANG_STRS);
        u32 units = gc_r32(strs + (gc_rs8(HUD_A_METRIC) ? 0x32Cu : 0x328u));
        char lab[32];
        u32 n = 0;
        for (; n < sizeof lab - 1 && gc_r8(units + n); n++) lab[n] = (char)gc_r8(units + n);
        lab[n] = 0;
        t->set_color(t->user, 0);
        t->draw_text(t->user, (s16)(lx + 1), (s16)(y + 1), lab);   /* shadow */
        t->set_color(t->user, 1);
        t->draw_text(t->user, (s16)lx, (s16)y, lab);
    }
    gc_w32(HUD_A_JUSTIFY_V, 3);
    gc_w32(HUD_A_JUSTIFY, 0);
    t->set_depth(t->user, -1.0f);
    return 1;
}

/* ---- 0x8010761C hud_elapsed_time --------------------------------------- */
void hud_clock_chars(f32 seconds, char out[9])
{
    s32 ms = (s32)(seconds * 1000.0f);
    if (ms < 0) ms = 0;
    out[0] = (char)(ms / 600000 % 6 + '0');
    out[1] = (char)(ms / 60000 % 10 + '0');
    out[2] = ':';
    out[3] = (char)(ms / 10000 % 6 + '0');
    out[4] = (char)(ms / 1000 % 10 + '0');
    out[5] = '.';
    out[6] = (char)(ms / 100 % 10 + '0');
    out[7] = (char)(ms / 10 % 10 + '0');
    out[8] = (char)(ms % 10 + '0');          /* computed but never drawn */
}

s32 hud_elapsed_time(u32 obj, const HudTextSink* t)
{
    (void)obj;
    u32 gs = gc_r32(HUD_A_GSTATE);
    if (gs & 8) return 1;
    if (!(gs & 0x400000u)) return 1;
    if (gc_rs8(HUD_A_CLOCK_ON) == 0) return 1;
    char buf[9];
    hud_clock_chars(gc_rf32(HUD_A_RACE_TIME), buf);
    t->set_depth(t->user, 0.0f);
    gc_w32(HUD_A_JUSTIFY_V, 3);
    gc_w32(HUD_A_JUSTIFY, 1);
    t->set_font(t->user, gc_rs16(HUD_A_NPLAYERS) == 1 ? 1 : 2);
    s32 w8 = t->char_width(t->user, '8') + 1;
    s8 old = (s8)t->set_spacing(t->user, 0);
    s32 wc = t->char_width(t->user, ':') + 1;
    t->set_spacing(t->user, old);
    u32 pos = HUD_A_CLOCK_POS + (u32)gc_rs16(HUD_A_NPLAYERS) * 8u;   /* row n-1 at +8n-8 */
    s16 y = (s16)gc_rs32(pos + 8 - 4);
    s32 x = gc_rs32(pos + 8 - 8) - half(w8 * 5 + wc * 2);
    for (s32 k = 0; k < 8; k++) {
        char s[2] = { buf[k], 0 };
        if (buf[k] != ':' && buf[k] != '.') {
            s[0] = '8';
            t->set_color(t->user, 0);
            t->draw_text(t->user, (s16)x, y, s);
            s[0] = buf[k];
        }
        t->set_color(t->user, 1);
        t->draw_text(t->user, (s16)x, y, s);
        if (k == 1 || k == 2 || k == 4 || k == 5) x += half(w8 + wc);
        else x += w8;
    }
    gc_w32(HUD_A_JUSTIFY_V, 3);
    gc_w32(HUD_A_JUSTIFY, 0);
    t->set_depth(t->user, -1.0f);
    return 1;
}

/* ---- 0x80109468 hud_minimap_raster ------------------------------------- */
s32 hud_minimap_raster(u32 obj)
{
    s32 n = gc_rs16(HUD_A_NPLAYERS);
    s8 hide = n >= 5 ? 1 : gc_rs8(HUD_A_MAP_ENABLE) == 0;
    if (hide != gc_rs8(obj + HUD_OBJ_HIDDEN)) {
        gc_w8(obj + HUD_OBJ_HIDDEN, (u8)hide);
        GC_STUB("hud_minimap_raster: 0x80094EC8 (element re-apply) not decompiled");
    }
    if (gc_rs8(obj + HUD_OBJ_HIDDEN) != 0) return 1;
    if (!(gc_r32(obj + HUD_OBJ_FLAGS) & 0x10)) return 1;
    if (gc_rs16(HUD_A_NPLAYERS) == 4)
        GC_STUB("hud_minimap_raster: 0x800EF5B0(obj, 0x80120E40, 0) (4-player layout) not decompiled");
    gc_w32(HUD_A_MAP_SIZE, (u32)(s32)gc_rs16(obj + HUD_OBJ_SIZE));
    u32 fl = gc_r32(obj + HUD_OBJ_FLAGS);
    if (fl & 0x10) {
        gc_w32(obj + HUD_OBJ_FLAGS, fl & 0xF);
        u32 row = HUD_A_MAP_POS + 8u + (u32)gc_rs16(HUD_A_NPLAYERS) * 8u;   /* 0x801160A8 + 8n */
        s32 sz = gc_rs32(HUD_A_MAP_SIZE);
        gc_w16(obj + HUD_OBJ_X, (u16)(gc_rs32(row - 8) - half(sz)));
        sz = gc_rs32(HUD_A_MAP_SIZE);
        gc_w16(obj + HUD_OBJ_Y, (u16)(gc_rs32(row - 4) - half(sz)));
        GC_STUB("hud_minimap_raster: 0x80094EC8 (element re-apply) not decompiled");
    }
    s32 dx = gc_rs16(HUD_A_MAP_MAX) - gc_rs16(HUD_A_MAP_MIN);
    s32 dz = gc_rs16(HUD_A_MAP_MAX + 4) - gc_rs16(HUD_A_MAP_MIN + 4);
    s32 W = gc_rs32(HUD_A_MAP_SIZE);
    s32 sx, sz;   /* sp3C, sp38 */
    if (dz < dx) { sx = W - 8; sz = (s32)((u32)dz * (u32)sx) / dx; }
    else         { sz = W - 8; sx = (s32)((u32)dx * (u32)sz) / dz; }
    s32 ox = half(W - sx - 8) + 4;   /* sp34 */
    s32 oz = half(W - sz - 8) + 4;   /* sp30 */
    u32 tex = gc_r32(gc_r32(obj + HUD_OBJ_SPRITE) + 0x18);
    for (s32 r = 0; r < W; r++)
        for (s32 c = 0; c < half(W); c++)
            gc_w8(tex + (u32)half(r * W) + (u32)c, 0);
    u32 cnt = gc_r16(HUD_A_MAP_NET);
    u32 pts = gc_r32(HUD_A_MAP_NET + 4);
    /* The section-skip branch at 0x80109780 is only reachable when index >=
     * count, which the loop never allows (dead code in the ROM). */
    for (u32 i = 0; i < cnt; i++) {
        u32 p = pts + i * 6;
        s32 col = (s32)((u32)(gc_rs16(p) - gc_rs16(HUD_A_MAP_MIN)) * (u32)sx) / dx + ox;
        s32 row = (s32)((u32)(gc_rs16(p + 4) - gc_rs16(HUD_A_MAP_MIN + 4)) * (u32)sz) / dz + oz;
        for (s32 a2 = row - 2; a2 <= row + 2; a2++) {
            for (s32 a0 = col - 2; a0 <= col + 2; a0++) {
                s32 w = gc_rs32(HUD_A_MAP_SIZE);
                if (a0 < 0 || !(a0 < w)) continue;
                if (a2 < 0 || !(a2 < w)) continue;
                u32 base = tex + (u32)half((w - a2 - 1) * w);
                s32 v = a0;
                if (gc_rs8(HUD_A_MIRROR) == 0) v = w - a0 - 1;
                u32 b = base + (u32)half(v);
                u8 o = gc_r8(b);
                int inner = col - 2 < a0 && a0 < col + 2 && row - 2 < a2 && a2 < row + 2;
                if (inner) {
                    if (v & 1) gc_w8(b, (u8)((o & 0xF0) | 0x0E));
                    else       gc_w8(b, (u8)((o & 0x0F) | 0xE0));
                } else if (v & 1) {
                    if ((o & 0x0F) != 0x0E) gc_w8(b, (u8)((o & 0xF0) | 0x0D));
                } else {
                    if ((o & 0xF0) != 0xE0) gc_w8(b, (u8)((o & 0x0F) | 0xD0));
                }
            }
        }
    }
    return 1;
}
