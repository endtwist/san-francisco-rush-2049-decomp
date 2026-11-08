/* ============================================================================
 * Rush 2049 front-end — DECOMPILED menu logic running in the Mac app.
 *
 * The functions below are byte-faithful ports of the decompiled ROM code
 * (SFRush2049-decomp/src/menu_input_mode_select.c, found via watchpoint
 * on selection 0x803B469C -> 0x80399EC4). ONLY the memory access is
 * redirected: instead of dereferencing real N64 addresses, RAM macros
 * index two arrays loaded with live RDRAM slices (fe_globals.bin =
 * 0x80110000..0x801A0000, fe_module_state.bin = 0x803B0000..0x803C0000,
 * both from a car-select-session dump where the module was resident).
 *
 * ROM ground truth: /tmp/m64dbg_input2.log
 * ==========================================================================*/
#ifndef FE_PORT_H
#define FE_PORT_H

#include <stdint.h>
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t  s32;
typedef int16_t  s16;

/* ---- RAM model ---- */
#define GLOBALS_BASE 0x80110000UL
#define GLOBALS_SIZE 0x90000UL
#define MODSTATE_BASE 0x803B0000UL
#define MODSTATE_SIZE 0x10000UL

extern u8 fe_globals[GLOBALS_SIZE];
extern u8 fe_modstate[MODSTATE_SIZE];

static inline volatile u8* fe_ptr(u32 addr) {
    if (addr >= GLOBALS_BASE && addr < GLOBALS_BASE + GLOBALS_SIZE)
        return &fe_globals[addr - GLOBALS_BASE];
    if (addr >= MODSTATE_BASE && addr < MODSTATE_BASE + MODSTATE_SIZE)
        return &fe_modstate[addr - MODSTATE_BASE];
    return 0;
}
/* RDRAM is big-endian; assemble every access by bytes so the reads match
 * the original MIPS lw/lh/lb exactly, regardless of host endianness. */
#define FE8(a)  (*fe_ptr((a)))
#define FE16(a) ((u16)((*fe_ptr((a)) << 8) | *fe_ptr((a) + 1)))
#define FE32(a) ((u32)((u32)*fe_ptr((a)) << 24 | (u32)*fe_ptr((a) + 1) << 16 | \
                  (u32)*fe_ptr((a) + 2) << 8 | (u32)*fe_ptr((a) + 3)))
#define FE_S32(a) ((s32)FE32(a))
static inline void fe_w32(u32 a, u32 v) {
    volatile u8* p = fe_ptr(a);
    if (!p) return;
    p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}
#define FE_W32(a, v) fe_w32((a), (v))

/* ---- ROM addresses (from the decomp) ---- */
#define BUTTONS_CUR     0x801174BCUL
#define BUTTONS_PREV    0x801174B4UL
#define CTL_STATE       0x8015694CUL
#define MODE_SELECTION  0x803B469CUL
#define MODE_CONFIRM    0x803B46A0UL
#define MODE_LAYOUT     0x803B4678UL
#define ITEM_ACTIVE_IDX 0x8014A108UL   /* progression index (s16): lh -0x5ef8(0x80150000) */

#define BTN_UP    0x0800u
#define BTN_DOWN  0x4000u

/* ---- API (called from Swift) ---- */
void fe_init(const void* globals, const void* modstate);
void fe_set_buttons(u32 cur, u32 prev);
void fe_set_ctl(u32 ctl);
void fe_tick_mode_select(void);
s32 fe_selection(void);
s32 fe_confirm(void);
void fe_clear_confirm(void);
s32 fe_item_active(s32 item);   /* 0x80399394 port */
u32 fe_first_string_index(void); /* menu def +0x2C via UI ctx 0x8017A4E0 */

/* ---- decompiled main-menu draw (0x803ADDA8) — command-list API ---- */
void fe_draw_main_menu(void);
void fe_reset_cmds(void);
int  fe_get_cmd_count(void);
int  fe_get_cmd(int i, int* type, int* color, int* font, int* centered,
               short* x, short* y, int* str_idx, unsigned char* digit,
               float* alpha, unsigned int* quad_arg);
const char* fe_str(int idx);   /* string table lookup for Swift */
const char* fe_title_str(void); /* screen-object title string */

#endif
