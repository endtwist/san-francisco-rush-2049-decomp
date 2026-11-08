/* ============================================================================
 * gamecore/frontend — registry of natively ported ROM functions.
 *
 * Ports call other ROM functions through fe_invoke(addr, ...). If the callee
 * has a native port (registered in fe_registry.c) it runs natively; else the
 * call goes to fe_ext() (platform services / loud stubs).
 *
 * The differential harness installs fe_native_filter so that only the
 * functions under test run natively and everything else is intercepted and
 * logged identically on the ROM-interpreter side.
 * ==========================================================================*/
#ifndef FE_NATIVE_H
#define FE_NATIVE_H
#include "fe_ext.h"

typedef FeRet (*FeNativeFn)(const FeCall *c);
typedef struct FeNative { u32 addr; FeNativeFn fn; const char *name; } FeNative;

extern const FeNative fe_natives[];          /* fe_registry.c, 0-terminated */
extern int (*fe_native_filter)(u32 addr);    /* NULL = all natives allowed */

const FeNative *fe_native_find(u32 addr);
FeRet fe_invoke(u32 addr, const FeCall *c);

static inline u32 fe_inv4(u32 addr, u32 a0, u32 a1, u32 a2, u32 a3)
{
    FeCall c; c.a[0] = a0; c.a[1] = a1; c.a[2] = a2; c.a[3] = a3;
    c.f12 = 0; c.f14 = 0; c.sp = fe_mem->sp;
    return fe_invoke(addr, &c).v0;
}
static inline u32 fe_inv0(u32 addr) { return fe_inv4(addr, 0, 0, 0, 0); }
static inline u32 fe_inv1(u32 addr, u32 a0) { return fe_inv4(addr, a0, 0, 0, 0); }
static inline u32 fe_inv2(u32 addr, u32 a0, u32 a1) { return fe_inv4(addr, a0, a1, 0, 0); }
static inline u32 fe_inv3(u32 addr, u32 a0, u32 a1, u32 a2) { return fe_inv4(addr, a0, a1, a2, 0); }
static inline FeRet fe_invf(u32 addr, f32 f12, f32 f14, u32 a1, u32 a2, u32 a3)
{
    FeCall c; c.a[0] = 0; c.a[1] = a1; c.a[2] = a2; c.a[3] = a3;
    c.f12 = f12; c.f14 = f14; c.sp = fe_mem->sp;
    return fe_invoke(addr, &c);
}

/* ---- ported functions (natural C signatures) ---- */
/* core gamecode */
void fe_set_next_game_state_800B5570(u32 state);
void fe_state_dispatch_800FD238(void);
/* ovl1 mode select (game state 0x40) */
s32  fe_mode_item_active_80399394(s32 item);
void fe_mode_select_input_80399D10(void);
u32  fe_draw_mode_select_803A6B50(u32 arg);
/* ovl1 main menu (game state 0x10) */
s32  fe_main_item_active_8038F744(s32 item);
void fe_draw_main_menu_803ADDA8(void);
/* core UI helpers */
void fe_mtx3_mul_vec_800A61B0(u32 v, u32 out, u32 m);
void fe_title_pos_calc_800A6244(u32 idx, u32 node, u32 gfx, u32 cam_out, u32 xy_out);

#endif
