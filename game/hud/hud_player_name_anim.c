/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : hud_player_name_anim   ROM addr 0x80106B3C   size 600 bytes
 *   source   : hand-corrected from cloud/work/registered-heads/seeds/hud_player_name_anim/group.c
 *              against the ROM disassembly (tools/port2/loop/mdis2.py hud_player_name_anim).
 *   fixes    : (1) the hide test compares the full masked word (flags & 0x400000)
 *              with the Hide byte — the draft truncated it to s8 first (always 0), so
 *              it never called Input_ApplyPadConfig when the bit was set; (2) the exit
 *              stores 3 to 0x80118E24 and 0 to 0x80118E20 (draft: both to E24);
 *              (3) the player count 0x80151AD0 is re-read after the font switch and
 *              after every text draw, as the ROM does.
 *   what     : blit callback: per player (0x8014A118 + i*0x4C -> slot 0x80144030 +
 *              b1*0x304, skipped when slot+6 != 0) draws one name string at the
 *              split-screen position table 0x80115FA8 (n*32 + i*8 - 0x20).
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

static void w2_lock_setup(s32 v)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)v));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
}

s32 pp_hud_player_name_anim(u32 blt);

/* hud_player_name_anim @ 0x80106B3C: hand decompiled (wave2/loop) */
s32 pp_hud_player_name_anim(u32 blt)
{
    PP_FRAME(_fp, 0x40);
    (void)_fp;
    u32 h = pp_ld_u32(0x801174B4u) & 0x400000u;
    s32 hide = pp_ld_s8(blt + 0x1A);
    if ((s32)h != hide) {
        pp_st_u8(blt + 0x1A, (u8)h);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
        hide = pp_ld_s8(blt + 0x1A);
    }
    if (hide != 0) {
        pp_st_u32(blt + 0x28, 0);
        return 0;
    }
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    w2_lock_setup(0xB);
    u32 w = pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x388)), pp_ai((u32)-1));
    s32 n = pp_ld_s16(0x80151AD0u);
    u32 lim = n >= 3 ? 160 : n >= 2 ? 240 : 320;
    if (lim + 8 < w) {
        w2_lock_setup(0xC);
        n = pp_ld_s16(0x80151AD0u);
    }
    for (s32 i = 0; i < n; i++) {
        if (!(pp_ld_u32(0x801174B4u) & 0x200000u)) continue;
        if (pp_ld_u32(0x801170FCu) != 0) continue;
        u32 sl = 0x80144030u + (u32)pp_ld_u8(0x8014A118u + (u32)i * 0x4C + 1) * 0x304;
        if (pp_ld_s8(sl + 6) != 0) continue;
        u32 p = 0x80115FA8u + (u32)(n << 5) + (u32)(i * 8);
        s32 x = pp_ld_s32(p - 0x20), y = pp_ld_s32(p - 0x1C);
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(pp_ld_u32(0x801146ACu + (u32)i * 4)));
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y),
                  pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x388)));
        n = pp_ld_s16(0x80151AD0u);
    }
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    return 1;
}

PPRet pp_thunk_hud_player_name_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_player_name_anim(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_player_name_anim = { "hud_player_name_anim", 0x80106B3Cu, "i", 'i', 32, pp_thunk_hud_player_name_anim, 'o' };
