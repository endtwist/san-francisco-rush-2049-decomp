/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : credits_scroll
 *   ROM addr : 0x800D67C0   size: 332 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/credits_scroll_grp/gr3_c.c (byte-matched; lock src/blob/groups/credits_scroll_grp/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/credits_scroll.c (see docs/058). */
#include "pp_rt.h"

static void pp_gfx_lock(void);
static void pp_gfx_unlock(void);
static s32 pp_font_set(s32 font);
void pp_credits_scroll(void);

static /* gfx_lock @ 0x00000000: mechanically ported by port.py */
void pp_gfx_lock(void)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    }
}

static /* gfx_unlock @ 0x00000000: mechanically ported by port.py */
void pp_gfx_unlock(void)
{
    {
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    }
}

static /* font_set @ 0x00000000: mechanically ported by port.py */
s32 pp_font_set(s32 font)
{
    {
        s32 old;
        pp_gfx_lock();
        old = (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)font));
        pp_gfx_unlock();
        return old;
    }
}

/* credits_scroll @ 0x800D67C0: mechanically ported by port.py */
void pp_credits_scroll(void)
{
    PP_FRAME(_fp, 80);
    {
        s32 w;
        pp_font_set(13);
        if (pp_ld_s8(0x8011064Cu))
            {
                pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(_fp + 0), pp_ai(0x8011F6B0u), pp_ai((u32)(pp_ld_s32(0x8015698Cu) + 1)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 233 * 4u)));
                w = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(_fp + 0), pp_ai((u32)-1));
            }
        else
            {
                w = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 52 * 4u)), pp_ai((u32)-1));
            }
        if (pp_ld_s32(0x80110648u))
            {
                pp_call_v(0x800B39BCu, "iiiii", "ui_box_move", 5, pp_ai((u32)pp_ld_s32(0x80110648u)), pp_ai((u32)(152 - pp_div_s32(w, 2))), pp_ai(6), pp_ai((u32)(pp_div_s32(w, 2) + 168)), pp_ai((u32)((s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0) + 14)));
            }
        else
            {
                pp_st_s32(0x80110648u, (s32)pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)(152 - pp_div_s32(w, 2))), pp_ai(6), pp_ai((u32)(pp_div_s32(w, 2) + 168)), pp_ai((u32)((s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0) + 14)), pp_ai(176), pp_ai(0), pp_ai(0), pp_ai(0)));
            }
    }
}

PPRet pp_thunk_credits_scroll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_credits_scroll();
    return r;
}
const PPPortInfo pp_info_credits_scroll = { "credits_scroll", 0x800D67C0u, "", 'v', 32, pp_thunk_credits_scroll, 'g' };
