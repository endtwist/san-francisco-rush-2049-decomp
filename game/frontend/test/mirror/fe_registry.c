/*
 * fe_registry — adapters and table of the natively ported front-end functions.
 *
 * One adapter per port unpacks the o32 argument registers (and the first stack word where needed) and calls the port; fe_natives maps ROM addresses to them: set_next_game_state, state_dispatch,
 * mode_item_active, draw_mode_select, mtx3_mul_vec, title_pos_calc, main_item_active, draw_main_menu and mode_select_input, among others. fe_native_filter, when set, lets a test restrict which run natively.
 *
 * ROM: none (C helper)
 */
#include "fe_cpu.h"

int (*fe_native_filter)(u32 addr) = 0;

static FeRet ret_v0(u32 v) { FeRet r; r.v0 = v; r.f0 = 0; return r; }

static FeRet ad_800B5570(const FeCall *c) { fe_set_next_game_state_800B5570(c->a[0]); return ret_v0(0); }
static FeRet ad_800FD238(const FeCall *c) { (void)c; fe_state_dispatch_800FD238(); return ret_v0(0); }
static FeRet ad_80399394(const FeCall *c) { return ret_v0((u32)fe_mode_item_active_80399394((s32)c->a[0])); }
static FeRet ad_803A6B50(const FeCall *c) { return ret_v0(fe_draw_mode_select_803A6B50(c->a[0])); }
static FeRet ad_800A61B0(const FeCall *c) { fe_mtx3_mul_vec_800A61B0(c->a[0], c->a[1], c->a[2]); return ret_v0(0); }
static FeRet ad_800A6244(const FeCall *c) { fe_title_pos_calc_800A6244(c->a[0], c->a[1], c->a[2], c->a[3], fe_r32(c->sp + 0x10)); return ret_v0(0); }
static FeRet ad_8038F744(const FeCall *c) { return ret_v0((u32)fe_main_item_active_8038F744((s32)c->a[0])); }
static FeRet ad_803ADDA8(const FeCall *c) { (void)c; fe_draw_main_menu_803ADDA8(); return ret_v0(0); }
static FeRet ad_80399D10(const FeCall *c) { (void)c; fe_mode_select_input_80399D10(); return ret_v0(0); }

const FeNative fe_natives[] = {
    {0x800B5570u, ad_800B5570, "set_next_game_state"},
    {0x800FD238u, ad_800FD238, "state_dispatch"},
    {0x80399394u, ad_80399394, "mode_item_active"},
    {0x80399D10u, ad_80399D10, "mode_select_input"},
    {0x803A6B50u, ad_803A6B50, "mode_select_draw"},
    {0x8038F744u, ad_8038F744, "main_item_active"},
    {0x803ADDA8u, ad_803ADDA8, "main_menu_draw"},
    {0x800A61B0u, ad_800A61B0, "mtx3_mul_vec"},
    {0x800A6244u, ad_800A6244, "title_pos_calc"},
    {0, 0, 0}
};

const FeNative *fe_native_find(u32 addr)
{
    for (const FeNative *n = fe_natives; n->addr; n++)
        if (n->addr == addr) return n;
    return 0;
}

FeRet fe_invoke(u32 addr, const FeCall *c)
{
    const FeNative *n = fe_native_find(addr);
    int allowed = !fe_native_filter || fe_native_filter(addr);
    if (n && allowed) return n->fn(c);
    if (allowed) {
        FeT3Fn t = fe_t3_find(addr);          /* T3 translation, if any */
        if (t) return fe_t3_enter(t, c);
    }
    return fe_ext(addr, c);
}
