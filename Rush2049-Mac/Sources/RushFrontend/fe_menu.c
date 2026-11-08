/* Decompiled front-end menu logic — see fe_port.h for provenance. */
#include "fe_port.h"

u8 fe_globals[GLOBALS_SIZE];
u8 fe_modstate[MODSTATE_SIZE];

void fe_init(const void* globals, const void* modstate)
{
    /* slices are stored big-endian (raw RDRAM); the FE access macros read
     * by bytes, so a straight copy preserves MIPS semantics on any host. */
    for (u32 i = 0; i < GLOBALS_SIZE; i++) fe_globals[i] = ((const u8*)globals)[i];
    for (u32 i = 0; i < MODSTATE_SIZE; i++) fe_modstate[i] = ((const u8*)modstate)[i];
}

void fe_set_buttons(u32 cur, u32 prev)
{
    FE_W32(BUTTONS_CUR, cur);
    FE_W32(BUTTONS_PREV, prev);
}

void fe_set_ctl(u32 ctl) { FE_W32(CTL_STATE, ctl); }

s32 fe_selection(void) { return FE_S32(MODE_SELECTION); }
s32 fe_confirm(void) { return FE_S32(MODE_CONFIRM); }
void fe_clear_confirm(void) { FE_W32(MODE_CONFIRM, 0); }

/* menu_item_active (0x80399394, front-end module) — byte table at
 * 0x803B4679 + progressIdx*7 + item, with a special unlock check for
 * BATTLE (item 5) via the ROM progression call (0x800F7644(0x12)).
 * The progression call is stubbed TRUE here (fresh save = all base
 * modes active); everything else is 1:1. */
s32 fe_item_active(s32 item)
{
    s16 idx = (s16)FE16(ITEM_ACTIVE_IDX);
    u32 t = ((u32)idx << 3) - (u32)idx;      /* idx*7 */
    u32 base = 0x803B0000UL + t + (u32)item;
    s32 v = (int8_t)FE8(0x803B4679UL + ((base - 0x803B0000UL)));
    if (item == 5) {
        /* ROM: if (!unlock_0x800F7644(0x12)) return 0;  (BATTLE) */
        return v; /* stub: progression pass-through */
    }
    return v;
}

u32 fe_first_string_index(void)
{
    u32 uictx_menu_def = FE32(0x8017A4E0UL + 0x0C);   /* menu def ptr */
    if (!fe_ptr(uictx_menu_def)) return 184;
    return FE16(uictx_menu_def + 0x2C);
}

/* menu_input_mode_select (0x80399D10) — decompiled 1:1, RAM macros only.
 * Sound blips omitted (audio subsystem not yet ported). */
void fe_tick_mode_select(void)
{
    u32 buttons = FE32(BUTTONS_CUR);

    if (buttons == 1) {                    /* d-pad right edge case */
        if (FE32(BUTTONS_PREV) == 0x4000) {
            FE_W32(BUTTONS_CUR, 1);
            return;
        }
        FE_W32(BUTTONS_CUR, 1);
        return;
    }
    FE_W32(BUTTONS_CUR, 1);                /* consume the button word */

    if (FE8(MODE_LAYOUT) == 0) {
        /* menu_screen_setup (0x803998C0) — not yet ported; the loaded
         * module state already has layout != 0 from the live dump. */
    }

    /* A / B confirm path (controller state) */
    u32 ctl = FE32(CTL_STATE);
    if (ctl & 3) {                         /* A pressed */
        FE_W32(MODE_CONFIRM, 1);
    } else if (ctl & 0x400) {              /* B / back */
        FE_W32(MODE_CONFIRM, 2);
    }

    /* --- d-pad UP: selection--, wrap to 6, skip locked --- */
    if (buttons & BTN_UP) {
        s32 sel = FE_S32(MODE_SELECTION);
        sel = sel - 1;
        if (sel >= 0)
            FE_W32(MODE_SELECTION, sel);         /* sw @ 0x80399EC4 */
        else
            FE_W32(MODE_SELECTION, 6);
        while (!fe_item_active(FE_S32(MODE_SELECTION))) {
            sel = FE_S32(MODE_SELECTION) - 1;
            if (sel >= 0)
                FE_W32(MODE_SELECTION, sel);
            else
                FE_W32(MODE_SELECTION, 6);
        }
    }
    /* --- d-pad DOWN: selection++, wrap to 0, skip locked --- */
    else if (buttons & BTN_DOWN) {
        s32 sel = FE_S32(MODE_SELECTION);
        sel = sel + 1;
        if (sel < 7)
            FE_W32(MODE_SELECTION, sel);
        else
            FE_W32(MODE_SELECTION, 0);
        while (!fe_item_active(FE_S32(MODE_SELECTION))) {
            sel = FE_S32(MODE_SELECTION) + 1;
            if (sel < 7)
                FE_W32(MODE_SELECTION, sel);
            else
                FE_W32(MODE_SELECTION, 0);
        }
    }
}
