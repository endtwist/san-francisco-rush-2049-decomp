/*
 * fe_frontend — app-facing front-end API and the platform side of the 2D UI services.
 *
 * fe_allow lists the functions that may run natively (the ones exercised by passing differential scenarios); everything else is a stub. ui_push and ui_sprintf collect the UI commands (text, boxes)
 * that the ROM's helper calls produce; fe_ui_handler implements those helper calls; fe_frontend_init_from_dump loads a snapshot, fe_frontend_set_input sets the controller edge word, fe_frontend_frame runs one
 * front-end frame (0x800FD464), fe_frontend_state and fe_frontend_game_mode read 0x801174B4 and 0x8014A110, and fe_frontend_draw walks the screen elements and returns their commands.
 *
 * ROM: none (C helper)
 */
#include "fe_frontend.h"
#include "fe_cpu.h"
#include <stdio.h>

/* ---- allowlist: exactly the functions exercised by passing differential
 *      scenarios (test/scenarios.inc flows + draw scenarios) with non-zero
 *      instruction coverage; functions whose code no scenario executed
 *      (0% coverage) are deliberately left out and stay STUBs. ---- */
static const u32 fe_allow[] = {
    /* state machine + handlers (flow_* scenarios) */
    0x800FD464u, 0x800CA3B4u, 0x800FD238u, 0x800FD024u, 0x800FBF88u, 0x800B5570u,
    0x8038F454u, 0x80390418u, 0x8038F744u, 0x8039842Cu,
    0x80394564u, 0x80394834u, 0x80394B00u, 0x80395E24u, 0x80396F44u, 0x80396FA0u, 0x80397FFCu,
    0x80399D10u, 0x80399394u, 0x8038E5DCu, 0x803A1EACu,
    /* draw callbacks (mode_draw_*, main_draw_*, t3_draw_* scenarios) */
    0x803A6B50u, 0x803AE1C0u, 0x803ADDA8u, 0x803A9EECu, 0x803A7B58u,
    0x803AECE4u, 0x803A4340u, 0x803A44FCu,
    /* UI helpers (ui_* / t3_text_* scenarios) */
    0x800A6244u, 0x800A61B0u, 0x800B71A0u, 0x800B3FA4u, 0x800B3D18u, 0x800B3F50u, 0x800B3F00u,
    0x800B42F0u, 0x800B4200u, 0x80097694u,
    0
};

int fe_frontend_allowed(u32 addr)
{
    for (int i = 0; fe_allow[i]; i++) if (fe_allow[i] == addr) return 1;
    return 0;
}

/* ---- UI command recording (platform side of the text helpers) ---- */
static FeUiCmd *ui_out; static int ui_max, ui_n;
static u8 ui_color = 1, ui_rgba[4] = {0xFF, 0xFF, 0xFF, 0xFF};
static f32 ui_fade = -1.0f;

static FeUiCmd *ui_push(u8 type)
{
    if (!ui_out || ui_n >= ui_max) return 0;
    FeUiCmd *c = &ui_out[ui_n++];
    memset(c, 0, sizeof *c);
    c->type = type;
    c->font = fe_r8(0x80149DA0u);              /* current font code (0x800B4200) */
    c->color = ui_color;
    memcpy(c->rgba, ui_rgba, 4);
    c->fade = ui_fade;
    return c;
}

/* minimal vsprintf for the formats the front end uses (%d %s %x %c %%) */
static void ui_sprintf(u32 buf, u32 fmt, const u32 *va, int nva)
{
    char out[96]; int o = 0, ai = 0;
    for (u32 k = 0; k < 64 && o < 90; k++) {
        char ch = (char)fe_r8(fmt + k);
        if (!ch) break;
        if (ch != '%') { out[o++] = ch; continue; }
        char f = (char)fe_r8(fmt + ++k);
        u32 v = ai < nva ? va[ai] : 0;
        if (f == 'd') { o += snprintf(out + o, sizeof out - (size_t)o, "%d", (s32)v); ai++; }
        else if (f == 'x') { o += snprintf(out + o, sizeof out - (size_t)o, "%x", v); ai++; }
        else if (f == 'c') { out[o++] = (char)v; ai++; }
        else if (f == 's') { for (u32 j = 0; j < 40 && o < 90; j++) { char s = (char)fe_r8(v + j); if (!s) break; out[o++] = s; } ai++; }
        else if (f == '%') out[o++] = '%';
    }
    out[o] = 0;
    for (int j = 0; j <= o; j++) fe_w8(buf + (u32)j, (u8)out[j]);
}

static FeRet fe_ui_handler(u32 addr, const FeCall *c)
{
    FeRet r = {0, 0.0f};
    switch (addr) {
    case 0x800B74A0u: ui_color = (u8)c->a[0]; return r;                       /* set_text_color */
    case 0x800B7360u: ui_color = 0xFF;                                         /* set_text_rgba */
        for (int i = 0; i < 4; i++) ui_rgba[i] = (u8)c->a[i];
        return r;
    case 0x800ED66Cu: ui_fade = c->f12; return r;                              /* ui_fade */
    case 0x800B71D4u: {                                                        /* draw_text */
        FeUiCmd *k = ui_push(FE_UI_TEXT);
        if (k) {
            k->x = (s16)c->a[0]; k->y = (s16)c->a[1];
            for (u32 j = 0; j < sizeof k->text - 1; j++) {
                char ch = (char)fe_r8(c->a[2] + j); k->text[j] = ch; if (!ch) break;
            }
        }
        return r;
    }
    case 0x800BEA3Cu: { FeUiCmd *k = ui_push(FE_UI_UNDERLINE); if (k) { k->arg0 = c->a[0]; k->arg1 = c->a[1]; } return r; }
    case 0x800B65B4u: { FeUiCmd *k = ui_push(FE_UI_FRAME); if (k) k->fade = c->f12; return r; }
    case 0x80004990u:   /* libc sprintf (boot) */
    case 0x800B4360u: { u32 va[2] = {c->a[2], c->a[3]}; ui_sprintf(c->a[0], c->a[1], va, 2); r.v0 = c->a[0]; return r; }
    case 0x80007C68u:                                                          /* memcpy */
        for (u32 i = 0; i < c->a[2]; i++) fe_w8(c->a[0] + i, fe_r8(c->a[1] + i));
        r.v0 = c->a[0]; return r;
    case 0x80007270u: case 0x800075E0u:
        /* osRecvMesg/osSendMesg on the UI mutex queue: the app runs the
         * front end on one thread, the lock is always free -> success */
        return r;
    default:
        return fe_ext_default(addr, c);
    }
}

int fe_frontend_init_from_dump(const char *path)
{
    FeMem *m = fe_mem_new();
    if (!m) return -1;
    if (fe_mem_load_dump(m, path) < 0) { fe_mem_free(m); return -1; }
    fe_mem_select(m);
    fe_ext_handler = fe_ui_handler;
    fe_native_filter = fe_frontend_allowed;
    return 0;
}

void fe_frontend_set_input(u32 edge_bits)
{
    fe_w32(0x8015694Cu, edge_bits);           /* global edge word */
    fe_w32(0x8014A11Cu, edge_bits);           /* player 1 edge word (player struct +4) */
}

int fe_frontend_frame(void)
{
    /* 0x8002EB70 counts graphics tasks still on the RSP; 0x800FD464 spins on
     * it before a state change. The app has no RSP task in flight. */
    fe_w16(0x8002EB70u, 0);
    fe_mem->sp = FE_STACK_TOP;
    return fe_inv0(0x800FD464u) != 0;
}

u32 fe_frontend_state(void) { return fe_r32(0x801174B4u); }
u32 fe_frontend_game_mode(void) { return fe_r32(0x8014A110u); }

/* screen-element walk of the UI frame driver 0x800A04C4 (0x800A0874..):
 * element i at 0x80140BF0 + i*32: +0 arg, +4 draw fn, +0x15 flags (0x80 =
 * has callback), +0x16 skip byte. The non-callback (sprite) path of the
 * driver is not ported: STUB. */
int fe_frontend_draw(FeUiCmd *out, int max)
{
    static int warned;
    ui_out = out; ui_max = max; ui_n = 0;
    ui_color = 1; ui_fade = -1.0f;
    u32 n = fe_r32(0x801613ACu);
    for (u32 i = 0; i < n && i < 256; i++) {
        u32 e = 0x80140BF0u + i * 32u;
        if (fe_rs8(e + 0x16) != 0) continue;
        if (fe_r8(e + 0x15) & 0x80) {
            u32 fn = fe_r32(e + 4);
            if (fn) { fe_mem->sp = FE_STACK_TOP; fe_inv1(fn, fe_r32(e)); }
        } else if (!warned) {
            warned = 1;
            fprintf(stderr, "STUB: UI frame driver sprite-element path (0x800A08F8) not ported\n");
        }
    }
    ui_out = 0;
    return ui_n;
}
