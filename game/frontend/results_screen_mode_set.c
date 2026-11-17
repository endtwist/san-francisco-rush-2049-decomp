/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : results_screen_mode_set   ROM addr 0x800F1210   size 1816 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              results_screen_mode_set); the draft candidates (src/blob/groups/func_800F2718_grp,
 *              cloud/work/frontier/dot_billboard_context_20261005) had the wrong
 *              case bodies (first switch cases 3-5, second switch 1-5 absent).
 *   IPA      : `mode` arrives in $s2 (tools/port2/loop/argmaps.txt); slot_state_setup
 *              (0x800B4200) takes its argument in $s2 and ghost_record_match in $fp
 *              (IPA maps in game/tests/oracle_loop/test/ipa_maps.txt).
 *   jump tables: 0x801245B8 (old mode 1..5), 0x801245CC (new mode 0..5).
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

#define W2_CUR      0x80140B20u   /* current screen mode */
#define W2_SND      0x801148CCu   /* looping sound handle */
#define W2_NPLAYERS 0x8014A108u

static void w2_clear(u32 slot)
{
    u32 h = pp_ld_u32(slot);
    if (h) {
        pp_call_v(0x800DC720u, "i", "sound_handles_array_clear", 1, pp_ai(h));
        pp_st_u32(slot, 0);
    }
}

static u32 w2_box_c(s32 x, s32 y, s32 w, s32 h, u32 colour)
{
    return pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)x), pp_ai((u32)y),
                     pp_ai((u32)w), pp_ai((u32)h), pp_ai(colour), pp_ai(0), pp_ai(0), pp_ai(0));
}
static u32 w2_box(s32 x, s32 y, s32 w, s32 h) { return w2_box_c(x, y, w, h, 0xB0u); }

static void w2_lock(s32 arg)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)arg));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
}

static s32 w2_sum(void) { return (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0); }

static void w2_wait(f32 t) { pp_call_v(0x800014F0u, "f", "func_800014F0", 1, pp_af(t)); }

/* per-player boxes: rect table 0x801148E8 + layout*48 + i*12 - 48 */
static void w2_player_boxes(void)
{
    for (s32 i = 0; i < pp_ld_s16(W2_NPLAYERS); i++) {
        u32 slot = 0x80149418u + (u32)i * 4u;
        if (pp_ld_u32(slot) != 0) continue;
        u32 r = 0x801148E8u + (u32)(pp_ld_s16(0x80151AD0u) * 48) + (u32)(i * 12) - 0x30u;
        s32 x = pp_ld_s16(r), y = pp_ld_s16(r + 2), w = pp_ld_s16(r + 4), h = pp_ld_s16(r + 6);
        pp_st_u32(slot, w2_box(x, y, w + x, h + y));
    }
    w2_wait(600.0f);
}

/* centred title box from object_manager_update(obj, -1) width */
static u32 w2_title(u32 obj)
{
    s32 width = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(obj), pp_ai((u32)-1));
    s32 sum = w2_sum();
    s32 half = width / 2;            /* MIPS: bgez/addiu 1/sra = truncating division */
    return w2_box(0x98 - half, 6, half + 0xA8, sum + 0xE);
}

void pp_results_screen_mode_set(s32 mode);

/* results_screen_mode_set @ 0x800F1210: hand decompiled (wave2/loop) */
void pp_results_screen_mode_set(s32 mode)
{
    s32 cur = pp_ld_s32(W2_CUR);
    if (mode == cur) return;
    if (pp_ld_s32(W2_SND) != 0) {
        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai((u32)pp_ld_s32(W2_SND)));
        pp_st_s32(W2_SND, 0);
        cur = pp_ld_s32(W2_CUR);
    }
    switch (cur) {                                   /* tear down the old mode */
    case 1:
    case 3:
        for (s32 i = 0; i < pp_ld_s16(W2_NPLAYERS); i++) w2_clear(0x80149418u + (u32)i * 4u);
        break;
    case 2:
        w2_clear(0x80146208u);
        break;
    case 4:
        for (u32 p = 0x80149798u; p != 0x801497A4u; p += 4) w2_clear(p);
        break;
    case 5:
        for (u32 p = 0x80149778u; p != 0x80149780u; p += 4) w2_clear(p);
        break;
    }
    pp_st_s32(W2_CUR, mode);
    s32 v = mode;
    switch (mode) {                                  /* set up the new mode */
    case 0:
        pp_call_v(0x800F1114u, "", "results_boxes_free", 0);
        v = pp_ld_s32(W2_CUR);
        break;
    case 1:
    case 3:
        w2_player_boxes();
        v = pp_ld_s32(W2_CUR);
        break;
    case 2: {
        u32 b = w2_box_c(0x53, 0x46, 0xED, 0x88, 0xC0u);   /* 800F14B0: 5th arg 0xC0 */
        pp_st_u32(0x80146208u, b);
        w2_wait(600.0f);
        v = pp_ld_s32(W2_CUR);
        break;
    }
    case 4: {
        const u32 s = 0x80149798u;
        if (pp_ld_u32(s) == 0) {
            w2_lock(0xD);
            pp_st_u32(s, w2_title(0x80120600u));
        }
        if (pp_ld_u32(s + 4) == 0) {
            w2_lock(0xA);
            s32 sum = w2_sum();
            pp_st_u32(s + 4, w2_box(0x5B, 0x33, 0xE5, sum * 3 + 0x3B));
        }
        if (pp_ld_u32(s + 8) == 0) {
            w2_lock(0xA);
            s32 sum = w2_sum();
            pp_st_u32(s + 8, w2_box(0x5B, 0x6A, 0xE5, sum * 5 + 0x72));
        }
        w2_wait(600.0f);
        pp_st_s32(0x80144DA0u, 0);
        pp_st_u8(0x801460C0u, 0);
        for (s32 k = 0; k != 4; k++)
            pp_call_v(0x800F0F44u, "i", "ghost_record_match", 1, pp_ai((u32)k));   /* IPA: $fp */
        v = pp_ld_s32(W2_CUR);
        break;
    }
    case 5: {
        pp_st_u8(0x801148D0u, pp_ld_s32(0x8014A110u) == 2 ? 2 : 0);
        pp_call_v(0x800F0914u, "", "results_standings_text", 0);
        const u32 s = 0x80149778u;
        if (pp_ld_u32(s) == 0) {
            w2_lock(0xD);
            u32 g = 0x8017A4E0u;
            u32 tab = pp_ld_u32(g + 0x10) + pp_ld_u16(pp_ld_u32(g + 0xC) + 0x36) * 4u;
            u32 obj = pp_ld_u32(tab + (u32)(pp_ld_s8(0x801148D0u) * 4));
            pp_st_u32(s, w2_title(obj));
        }
        if (pp_ld_u32(s + 4) == 0)
            pp_st_u32(s + 4, w2_box(8, 0x4B, 0x138, 0xC8));
        w2_wait(pp_ld_s32(0x8014A110u) == 2 ? 30.0f : 15.0f);
        v = pp_ld_s32(W2_CUR);
        break;
    }
    }
    if (v != 0) {
        u32 h = pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x801148A8u), pp_ai(1));
        pp_st_u32(W2_SND, h);
    }
}

PPRet pp_thunk_results_screen_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_screen_mode_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_screen_mode_set = { "results_screen_mode_set", 0x800F1210u, "i", 'v', 32, pp_thunk_results_screen_mode_set, 'o' };
