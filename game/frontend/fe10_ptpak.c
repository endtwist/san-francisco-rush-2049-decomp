/* gamecore/frontend/fe10_ptpak.c — lane b13a "playthrough" (docs/095): the CONTROLLER PAK manager screen
 * (front-end overlay ovl1, image A, game state 0x04000000; entered by holding START at power-on, docs/083
 * sec. 7.2 / docs/084 sec. 3a) and four main-image functions the game enters on the ghost / pak / cheat /
 * reset paths. Hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py ADDR fn, dumps/b13a/dis/ADDR.s);
 * every ROM store and call kept in ROM order, every value read from the mirror, no ROM data compiled in
 * (jump tables 0x803B9508 / 0x803B9834 are `switch`es on the same index, their targets read from the code).
 * Registered through gamecore/ported/hand/playthru_adapters.c (overlay ones origin 'A', main image 'h').
 *
 * Pak-manager words (ovl1 .bss): s32 0x803B9BB0 page (0 controller list, 1 note list, 2 delete confirm,
 * 3 / 4 message pages), s32 0x803B9BB4 note slots (8), s8 0x803B9BB8 confirm flag, s16 0x803B9BBA selected
 * controller, s16 0x803B9BBC free pages, u32 0x803B9BC0 selected note, s16 0x803B9BC4 note count (16),
 * s16 0x803B9BC6 note cursor, s16 0x803B9E38 list top, s16 0x803B9E3A rows shown, s16 0x803B9E3C row cursor;
 * s8 0x803B46A8 set up, u32 0x803B46AC blit handle, s8 0x803B46B0 draw enable, u32 0x803B46B4 message box.
 *
 * 0x803990D0 fe_pak_screen (state 0x04000000 handler, frame 0x70): first pass (s8 0x803B46A8 == 0): copies
 *   the 0x24-byte blit record 0x803B46B8 to sp+0x44, page 0 (0x80398B40 with s0 = 0), 0x800B8374 () when the
 *   game state has a bit of 0x7C03FFFE, 0x803B46AC = 0x800B37E8 (0, 0, sp+0x44, 1), 0x800C9158 (-1, 1),
 *   0x803B46A8 = 1. Message box up (0x803B46B4 != 0): 0x800DD4AC (s16 ctrl, sp+0x6A, sp+0x69, sp+0x6B,
 *   0x8039A24C), its s8 at sp+0x6B != 0 closes it; 0x803B46B0 = 0; return. Else 0x803B46B0 = 1; for pad
 *   0..3 while 0x800A361C (pad) == 0 (a hit: page 0 and stop); then the page switch (< 5): 0 0x80398E70,
 *   1 0x80398C3C, 2 delete confirm (START/Z 0x3000: 0x800B5F88 (edge), toggle s8 0x803B9BB8; A: sound
 *   0x25, if confirmed 0x800A2680 (note), free pages, re-find the note; then page 1; B/C: 0x800B5FC4 (edge),
 *   page 1), 3 / 4 any of A B (7): 0x800B5FC4 (edge), page 0.
 * 0x80398B40 fe_pak_set_page (implicit s0 = page): page 1: 0x803B9BB4 = 8, free pages = 0x800A35BC (ctrl),
 *   0x803B9BC4 = 16, rows shown = min(8, 16); page 2: 0x803B9BB8 = 0; every page: 0x803B9BB0 = s0.
 * 0x80398BF0 fe_pak_note_find (a0 = note index): walks the list *(0x80144D68 + 16 * ctrl), nodes n with
 *   record *n, until byte rec+0x11 == a0; returns the node (or 0).
 * 0x80398C3C fe_pak_list_input: the note list cursor on the repeat word 0x80149784 (UP 0x400 / DOWN 0x800
 *   with wrap and scrolling of the 8-row window), re-finds the note on a move; START+held A or A+held START
 *   (edge 0x100 / 0x80 against held 0x80156944): sound 0x2B and page 2 if a note is selected; A/B (5):
 *   sound 0x26, page 0.
 * 0x80398E70 fe_pak_ctrl_input: the controller cursor (UP / DOWN on the edge word, 0..3 with wrap); A (2):
 *   sound 0x25, then no controller (s8 0x80156CF0 [16 ctrl] == 0) -> message 1 (0x800DDFAC (ctrl, 1, 10,
 *   0x32, 0x12C, 0x8C), 0x803B46B4 = 1), no pak (0x800A1A3C) -> message 2, 0x800A35F8 -> page 4,
 *   0x80094FC4 -> page 3, else cursor / top / row 0, the first note, page 1. B / START (5): 0x800B5FC4 (edge),
 *   next game state 0x800B5570 (s8 0x80149414 ? 0x40000000 : 2), and if set up: release the blit
 *   (0x800B358C), 0x800B557C ().
 * 0x803A7918 fe_pak_draw (blit callback, a0 saved in the caller's home slot, returns 1, frame 0x260):
 *   render_helper (0), font 0xD, colour 0xC, the title string (*0x8017A4E4 + 0x274) centred at y 10; when
 *   0x803B46B0 the page draw: 0 0x803A7620, 1 0x803A7180, 2 0x803A6F2C, 3 / 4 a message panel (strings
 *   +0x1A8 / +0x29C, 0x803B8904 / 0x803B8908, +0x198 into sp+0x158 / sp+0x50, 0x800BE078 (0xA0, 0x82, 0x12C,
 *   0xA0, -1, 0, buf)); render_helper (-1).
 * 0x803A7180 fe_pak_draw_notes (frame 0xA8, uses the caller's s registers): controller name line, the column
 *   heads, one row per shown note (number, name + extension, pages), the cursor arrow, the free-pages line
 *   and the sprintf 0x80004990 status line.
 * 0x803A7620 fe_pak_draw_ctrls (frame 0x90): CONTROLLER 1..4 with the state text of each pad.
 * 0x800D510C ghost_race_setup (frame 0x40): GHOST RACE (mode 2) only: 0x80114738 = 1; for every player
 *   slot s3 < s16 0x8014A108 with a ghost record pointer 0x80152698 [s3]: clears it and the s16 at
 *   0x8014A250 + 0x808 s3 + 0x71C; rec = **(*ptr + 0x28): byte rec+5 > 0 -> 0x800CBE8C (ptr); < 0 -> byte = 0
 *   and, if the player's s8 +0xEF (0x80152818 + 0x3B8 s3) is set, f32 +0xF0 -> rec+0x38, rec+0x50 ->
 *   rec+0x54, 0x80140800 = rec, else the audio buffer rec+0x4C freed under the lock 0x80152770 and cleared.
 *   Then s16 0x8014A108 = 1, 0x80114738 = 0. 0x80140800 = 0 on entry in every mode.
 * 0x800A2378 MaxPathZeroControls (a0 handle, a1 mode; frame 0x58; returns the s8 0x80144038 [0x304 pad]):
 *   lock queue 0x801497D0 (created + primed once, s8 0x8011194C), pad byte +7 = 1, +8 = 0, then 0x800A1F18
 *   with a2 = a0 and the caller-frame word sp+4 = a1 (its implicit interface), +8 = its result, +7 = 0, unlock.
 * 0x8010DCFC (a0 = object; frame 0x88): the CONE MINES / CAR MINES cheat object hit (docs/054): cone mines
 *   (s8 0x8013FECD) on a cone (object kind 0xEC) -> player byte +0x35F = 1, model 0x8008AE8C (obj+0xC, 0, 15),
 *   flags &= ~6; car mines (s8 0x8013FECC) likewise plus 0x800AF06C (obj+0x44, 0, 0.4f, 1) and the player
 *   record byte 0x8014A250 + 0x808 p + 0x640 set; else a new explosion from 0x80090284 linked on 0x801391F0.
 * 0x80001E58 apply_display_mode: osViSetMode (*0x8002EBFC).
 *
 * fe10-mutate targets: pak_ghost,pak,pakpage,pakfind,paklist,pakctrl,pakdraw,paknotes,pakctrls,maxpath,mines,dispmode,pakdnext,pakdmark,paktdd,saveset,ghostnew,ghostsave,pakboxcb,pakdel,tpm,dsp ; funcs: ghost_record_save_port,pak_dirty_next_port,pak_dirty_mark_port,track_data_decompress_port,save_settings_port,ghost_note_create_port,fe_pak_screen,fe_pak_set_page,fe_pak_note_find,fe_pak_list_input,fe_pak_ctrl_input,fe_pak_draw,fe_pak_draw_notes,fe_pak_draw_ctrls,ghost_race_setup_port,maxpath_zero_controls,mines_object_hit,apply_display_mode_port,fe_pak_box_cb,fe_pak_draw_delete,sfx,cprint,spdh_y,list_find,msg_panel,track_process_main_port,tpm_lock,tpm_unlock,draw_speedometer_port,dsp_write,dsp_reset_opts,dsp_sum,dsp_table */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define EDGE   0x8015694Cu
#define HELD   0x80156944u
#define REPT   0x80149784u
#define PAGE   0x803B9BB0u
#define SLOTS  0x803B9BB4u
#define CONF   0x803B9BB8u
#define CTRL   0x803B9BBAu
#define FREEP  0x803B9BBCu
#define NOTE   0x803B9BC0u
#define NCNT   0x803B9BC4u
#define NCUR   0x803B9BC6u
#define LTOP   0x803B9E38u
#define LROWS  0x803B9E3Au
#define LCUR   0x803B9E3Cu
#define SETUP  0x803B46A8u
#define BLIT   0x803B46ACu
#define DRAWON 0x803B46B0u
#define MSGBOX 0x803B46B4u
#define STRS   0x8017A4E4u


/* sound effect k through 0x80092360 (k, 0, 1, 0) */
static void sfx(u32 k)
{
    CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(k), A(0), A(1), A(0));
}

/* ---- 0x80398B40 --------------------------------------------------------------------------------- */
void fe_pak_set_page(u32 s0)
{
    if (s0 == 1) {
        pp_st_u32(SLOTS, 8);
        u32 v = CI(0x800A35BCu, "i", "func_800A35BC", 1, A((u32)(s32)pp_ld_s16(CTRL)));
        pp_st_s16(FREEP, (s16)v);
        pp_st_s16(NCNT, 0x10);
        s32 a0 = pp_ld_s16(NCNT);
        s32 v1 = pp_ld_s32(SLOTS);
        if (v1 < a0) pp_st_s16(LROWS, (s16)v1);
        else pp_st_s16(LROWS, (s16)a0);
    } else if (s0 == 2) {
        pp_st_s8(CONF, 0);
    }
    pp_st_u32(PAGE, s0);
}

/* ---- 0x80398BF0 --------------------------------------------------------------------------------- */
u32 fe_pak_note_find(u32 a0)
{
    u32 v1 = pp_ld_u32(0x80144D68u + ((u32)(s32)pp_ld_s16(CTRL) << 4));
    if (v1 != 0) {
        u32 v0 = pp_ld_u32(v1);
        for (;;) {
            if (a0 == pp_ld_u8(v0 + 0x11)) break;
            v1 = pp_ld_u32(v0);
            if (v1 == 0) break;
            v0 = pp_ld_u32(v1);
        }
    }
    return v1;
}

/* ---- 0x80398C3C --------------------------------------------------------------------------------- */
void fe_pak_list_input(void)
{
    u32 v0 = pp_ld_u32(REPT);
    if (v0 & 0x400) {
        sfx(0x28);
        pp_st_s16(NCUR, (s16)(pp_ld_s16(NCUR) - 1));
        if (pp_ld_s16(NCUR) < 0) pp_st_s16(NCUR, (s16)(pp_ld_s16(NCNT) - 1));
        s32 v1 = pp_ld_s16(NCNT);
        if (pp_ld_s16(LROWS) < v1) {
            s32 c = pp_ld_s16(LCUR);
            if (c != 0) pp_st_s16(LCUR, (s16)(c - 1));
            else {
                pp_st_s16(LTOP, (s16)(pp_ld_s16(LTOP) - 1));
                if (pp_ld_s16(LTOP) < 0) pp_st_s16(LTOP, (s16)(v1 - 1));
            }
        }
    } else if (v0 & 0x800) {
        sfx(0x27);
        pp_st_s16(NCUR, (s16)(pp_ld_s16(NCUR) + 1));
        s32 t9 = pp_ld_s16(NCUR), v1 = pp_ld_s16(NCNT);
        if (!(t9 < v1)) pp_st_s16(NCUR, 0);
        s32 a0 = pp_ld_s16(LROWS);
        if (a0 < v1) {
            s32 c = pp_ld_s16(LCUR);
            if (a0 == c + 1) {
                pp_st_s16(LTOP, (s16)(pp_ld_s16(LTOP) + 1));
                if (!(pp_ld_s16(LTOP) < v1)) pp_st_s16(LTOP, 0);
            } else pp_st_s16(LCUR, (s16)(c + 1));
        }
    }
    if (pp_ld_u32(REPT) & 0xC00) pp_st_u32(NOTE, fe_pak_note_find((u32)(s32)pp_ld_s16(NCUR)));
    v0 = pp_ld_u32(EDGE);
    int pick = 0;
    if ((v0 & 0x100) && (pp_ld_u32(HELD) & 0x80)) pick = 1;
    else if ((pp_ld_u32(HELD) & 0x100) && (v0 & 0x80)) pick = 1;
    if (pick) {
        sfx(0x2B);
        if (pp_ld_u32(NOTE) != 0) fe_pak_set_page(2);
        return;
    }
    if (v0 & 5) {
        sfx(0x26);
        fe_pak_set_page(0);
    }
}

/* ---- 0x80398E70 --------------------------------------------------------------------------------- */
void fe_pak_ctrl_input(void)
{
    PP_FRAME_ROM(fp, 0x20);
    u32 a0 = pp_ld_u32(EDGE);
    if (a0 & 0x400) {
        sfx(0x28);
        pp_st_s16(CTRL, (s16)(pp_ld_s16(CTRL) - 1));
        if (pp_ld_s16(CTRL) < 0) pp_st_s16(CTRL, 3);
    } else if (a0 & 0x800) {
        sfx(0x27);
        pp_st_s16(CTRL, (s16)(pp_ld_s16(CTRL) + 1));
        if (!(pp_ld_s16(CTRL) < 4)) pp_st_s16(CTRL, 0);
    }
    a0 = pp_ld_u32(EDGE);
    if (a0 & 2) {
        sfx(0x25);
        u32 c = (u32)(s32)pp_ld_s16(CTRL);
        if (pp_ld_s8(0x80156CF0u + (c << 4)) == 0) {
            pp_st_u32(fp + 0x14, 0x8C);
            pp_st_u32(fp + 0x10, 0x12C);
            CV(0x800DDFACu, "iiiiii", "display_settings", 6, A(c), A(1), A(0xA), A(0x32), A(0x12C), A(0x8C));
            pp_st_u32(MSGBOX, 1);
            return;
        }
        if (CI(0x800A1A3Cu, "i", "func_800A1A3C", 1, A(c)) == 0) {
            pp_st_u32(fp + 0x14, 0x8C);
            pp_st_u32(fp + 0x10, 0x12C);
            CV(0x800DDFACu, "iiiiii", "display_settings", 6, A((u32)(s32)pp_ld_s16(CTRL)), A(2), A(0xA), A(0x32),
               A(0x12C), A(0x8C));
            pp_st_u32(MSGBOX, 2);
            return;
        }
        if (CI(0x800A35F8u, "i", "func_800A35F8", 1, A((u32)(s32)pp_ld_s16(CTRL))) != 0) { fe_pak_set_page(4); return; }
        if (CI(0x80094FC4u, "i", "func_80094FC4", 1, A((u32)(s32)pp_ld_s16(CTRL))) != 0) { fe_pak_set_page(3); return; }
        pp_st_s16(NCUR, 0);
        s32 n = pp_ld_s16(NCUR);
        pp_st_s16(LCUR, (s16)n);
        pp_st_s16(LTOP, pp_ld_s16(LCUR));
        pp_st_u32(NOTE, fe_pak_note_find((u32)n));
        fe_pak_set_page(1);
        return;
    }
    if (!(a0 & 5)) return;
    CV(0x800B5FC4u, "i", "resource_type_select", 1, A(a0));
    u32 nx = pp_ld_s8(0x80149414u) != 0 ? 0x40000000u : 2u;
    CV(0x800B5570u, "i", "func_800B5570", 1, A(nx));
    if (pp_ld_s8(SETUP) == 0) return;
    u32 h = pp_ld_u32(BLIT);
    pp_st_s8(SETUP, 0);
    if (h != 0) {
        CV(0x800B358Cu, "i", "sound_stop", 1, A(h));
        pp_st_u32(BLIT, 0);
    }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
}

/* ---- 0x803990D0 --------------------------------------------------------------------------------- */
void fe_pak_screen(void)
{
    PP_FRAME_ROM(fp, 0x70);
    if (pp_ld_s8(SETUP) == 0) {
        for (u32 o = 0; o < 0x24; o += 12) {   /* the blit record 0x803B46B8 -> sp+0x44, three words a pass */
            pp_st_u32(fp + 0x44 + o, pp_ld_u32(0x803B46B8u + o));
            pp_st_u32(fp + 0x48 + o, pp_ld_u32(0x803B46BCu + o));
            pp_st_u32(fp + 0x4C + o, pp_ld_u32(0x803B46C0u + o));
        }
        fe_pak_set_page(0);
        if (pp_ld_u32(0x801174B4u) & 0x7C03FFFEu) CV(0x800B8374u, "", "particle_lifetime_set", 0);
        pp_st_u32(BLIT, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(fp + 0x44), A(1)));
        CV(0x800C9158u, "ii", "player_state_set", 2, A(0xFFFFFFFFu), A(1));
        pp_st_s8(SETUP, 1);
    }
    if (pp_ld_u32(MSGBOX) != 0) {
        pp_st_u32(fp + 0x10, 0x8039A24Cu);
        CV(0x800DD4ACu, "iiiii", "control_settings", 5, A((u32)(s32)pp_ld_s16(CTRL)), A(fp + 0x6A), A(fp + 0x69),
           A(fp + 0x6B), A(0x8039A24Cu));
        if (pp_ld_s8(fp + 0x6B) != 0) pp_st_u32(MSGBOX, 0);
        pp_st_s8(DRAWON, 0);
        return;
    }
    pp_st_s8(DRAWON, 1);
    u32 s0 = 0;
    for (;;) {
        u32 v = CI(0x800A361Cu, "i", "func_800A361C", 1, A(s0));
        s0++;
        if (v != 0) { fe_pak_set_page(0); break; }
        if (s0 == 4) break;
    }
    u32 pg = pp_ld_u32(PAGE);
    if (pg >= 5) return;
    switch (pg) {
    case 0: fe_pak_ctrl_input(); return;
    case 1: fe_pak_list_input(); return;
    case 2: {
        u32 e = pp_ld_u32(EDGE);
        if (e & 0x3000) {
            CV(0x800B5F88u, "i", "audio_doppler", 1, A(e));
            s8 c = pp_ld_s8(CONF);
            pp_st_s8(CONF, (s8)((u32)(s32)c < 1u));
            e = pp_ld_u32(EDGE);
        }
        if (e & 2) {
            sfx(0x25);
            if (pp_ld_s8(CONF) != 0) {
                CV(0x800A2680u, "i", "AdjustSpeed", 1, A(pp_ld_u32(NOTE)));
                u32 v = CI(0x800A35BCu, "i", "func_800A35BC", 1, A((u32)(s32)pp_ld_s16(CTRL)));
                pp_st_s16(FREEP, (s16)v);
                pp_st_u32(NOTE, fe_pak_note_find((u32)(s32)pp_ld_s16(NCUR)));
            }
            fe_pak_set_page(1);
            return;
        }
        if (e & 5) {
            CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
            fe_pak_set_page(1);
        }
        return;
    }
    default: {   /* 3, 4 */
        u32 e = pp_ld_u32(EDGE);
        if (e & 7) {
            CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
            fe_pak_set_page(0);
        }
        return;
    }
    }
}

/* the string s centred: sound_pitch_diff_halved (s, w) is the x; state_utility (x, y, s) */
static void cprint(u32 s, u32 w, u32 y)
{
    u32 x = CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s), A(w));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)y), A(s));
}
/* sound_pitch_diff_halved first, the y read after it (ROM order) */
static u32 spdh_y(u32 s, u32 w)
{
    return (u32)(s32)(s16)CI(0x800B71A0u, "ii", "sound_pitch_diff_halved", 2, A(s), A(w));
}

/* ---- 0x803A7180 --------------------------------------------------------------------------------- */
void fe_pak_draw_notes(void)
{
    PP_FRAME_ROM(fp, 0xA8);
    u32 s7 = 0x2D;
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 s3 = fp + 0x44, s4;
    if (pp_ld_u32(NOTE) != 0) {
        u32 t8 = pp_ld_u32(0x8017A4ECu), t7 = pp_ld_u32(0x8017A4F0u);
        CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s3), A(pp_ld_u32(t7 + 4u * pp_ld_u16(t8 + 0x5E))));
        u32 ix = pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x5E);
        if (pp_ld_u32(pp_ld_u32(0x8017A4F0u) + 4u * ix + 4) != 0) {
            CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s3), A(0x803B88DCu));
            u32 a = pp_ld_u32(0x8017A4ECu), b = pp_ld_u32(0x8017A4F0u);
            CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s3), A(pp_ld_u32(b + 4u * pp_ld_u16(a + 0x5E) + 4)));
        }
        cprint(s3, 0xA0, 0x2D);
        s7 = 0x37;
    }
    CV(0x800B71D4u, "iii", "state_utility", 3, A(0x23), A(0x41), A(pp_ld_u32(pp_ld_u32(STRS) + 0x150)));
    u32 x = spdh_y(pp_ld_u32(pp_ld_u32(STRS) + 0x15C), 0xFF);
    CV(0x800B71D4u, "iii", "state_utility", 3, A(x), A(0x41), A(pp_ld_u32(pp_ld_u32(STRS) + 0x15C)));
    u32 s6 = 0x50;
    CI(0x800B42F0u, "i", "object_create", 1, A(0xE));
    s32 s5 = 0;
    if (pp_ld_s16(LROWS) > 0) {
        s4 = fp + 0x34;
        do {
            s32 s0 = pp_ld_s16(LTOP) + s5, v0 = pp_ld_s16(NCNT);
            if (!(s0 < v0)) s0 -= v0;
            u32 s1 = fe_pak_note_find((u32)s0);
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(s0 == pp_ld_s16(NCUR) ? 0x16u : 1u));
            CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(s3), A(0x803B88E0u), A((u32)(s0 + 1)));
            u32 xx = spdh_y(s3, 0x17);
            u32 s2 = (u32)(s32)(s16)s6;
            CV(0x800B71D4u, "iii", "state_utility", 3, A(xx), A(s2), A(s3));
            if (s1 != 0) {
                CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s3), A(pp_ld_u32(s1) + 0x12));
                CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s4), A(pp_ld_u32(s1) + 0x35));
                if (pp_ld_u8(fp + 0x34) != 0) {
                    CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s3), A(0x803B88E4u));
                    CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s3), A(s4));
                }
            } else {
                CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s3), A(pp_ld_u32(pp_ld_u32(STRS) + 0x254)));
            }
            CV(0x800B71D4u, "iii", "state_utility", 3, A(0x23), A(s2), A(s3));
            u32 a2 = s1 ? pp_ld_u32(pp_ld_u32(s1) + 0x44) : 0;
            CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(s4), A(0x803B88E8u), A(a2));
            xx = spdh_y(s4, 0xFF);
            CV(0x800B71D4u, "iii", "state_utility", 3, A(xx), A(s2), A(s4));
            if (s0 == pp_ld_s16(NCUR) && s1 != 0) {
                CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                cprint(s3, 0xA0, s7);
                s7 += 0xA;
            }
            s5++;
            s6 += 0xC;
        } while (s5 < pp_ld_s16(LROWS));
    }
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    if (pp_ld_u32(NOTE) != 0) {
        u32 a0 = pp_ld_u32(pp_ld_u32(STRS) + 0x14C);
        if (a0 != 0) {
            u32 xx = spdh_y(a0, 0xA0);
            CV(0x800B71D4u, "iii", "state_utility", 3, A(xx), A((u32)(s32)(s16)s7), A(pp_ld_u32(pp_ld_u32(STRS) + 0x14C)));
        }
    }
    CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(s3), A(0x803B88ECu), A((u32)(s32)pp_ld_s16(FREEP)));
    u32 a2 = pp_ld_s16(FREEP) == 1 ? pp_ld_u32(pp_ld_u32(STRS) + 0x154) : pp_ld_u32(pp_ld_u32(STRS) + 0x158);
    CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s3), A(a2));
    a2 = pp_ld_s16(FREEP) == 1 ? pp_ld_u32(pp_ld_u32(STRS) + 0x16C) : pp_ld_u32(pp_ld_u32(STRS) + 0x170);
    CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s3), A(a2));
    cprint(s3, 0xA0, 0xB6);
    u32 v0 = pp_ld_u32(STRS);
    u32 t9 = pp_ld_u8(0x803BA7EBu);
    u32 b6 = pp_ld_u32(v0 + 0x160), b7 = pp_ld_u32(v0 + 0x168);
    pp_st_u32(fp + 0x10, t9);
    u32 w158 = pp_ld_u32(v0 + 0x158);
    pp_st_u32(fp + 0x14, w158);
    u32 w26c = pp_ld_u32(v0 + 0x26C);
    pp_st_u32(fp + 0x18, w26c);
    CV(0x80004990u, "iiiiiii", "libc_sprintf", 7, A(s3), A(0x803B88F0u), A(b6), A(b7), A(t9), A(w158), A(w26c));
    cprint(s3, 0xA0, 0xC0);
}

/* the note-list walk of 0x803A7620: nodes n, record r = *(*n + off), until byte r[0]+0x10 == pad */
static u32 list_find(u32 a1, u32 off, u32 pad)
{
    if (a1 == 0) return 0;
    u32 v0 = pp_ld_u32(a1);
    for (;;) {
        u32 v1 = pp_ld_u32(v0 + off);
        if (v1 != 0 && pad == pp_ld_u8(pp_ld_u32(v1) + 0x10)) return a1;
        a1 = pp_ld_u32(v0);
        if (a1 == 0) return 0;
        v0 = pp_ld_u32(a1);
    }
}

/* ---- 0x803A7620 --------------------------------------------------------------------------------- */
void fe_pak_draw_ctrls(void)
{
    PP_FRAME_ROM(fp, 0x90);
    u32 s6 = 0x80156CF0u, s3 = 0x40, s7 = fp + 0x50, s1 = fp + 0x78, s0 = 0, s5;
    const u32 G = 0x8017A4E0u;
    do {
        CI(0x800B42F0u, "i", "object_create", 1, A((s32)s0 == pp_ld_s16(CTRL) ? 0xAu : 0xBu));
        CV(0x800B74A0u, "i", "dispatch_handler", 1, A((s32)s0 == pp_ld_s16(CTRL) ? 0x16u : 1u));
        s5 = s0 + 1;
        CV(0x800B4360u, "iiii", "sprintf_wrapper", 4, A(s7), A(0x803B88D4u), A(pp_ld_u32(pp_ld_u32(G + 4) + 0x1EC)), A(s5));
        u32 x = spdh_y(s7, 0xA0);
        u32 a3 = (s32)s0 == pp_ld_s16(CTRL) ? 1u : 0u;
        CV(0x800B71D4u, "iii", "state_utility", 3, A(x), A((u32)(s32)(s16)(s3 - a3)), A(s7));
        u32 fmt, off;
        if (pp_ld_s8(s6) == 0) { fmt = 0x803B889Cu; off = 0x294; }
        else if (CI(0x800A1A3Cu, "i", "func_800A1A3C", 1, A(s0)) == 0) { fmt = 0x803B88A4u; off = 0x2A0; }
        else if (CI(0x800A35F8u, "i", "func_800A35F8", 1, A(s0)) != 0) { fmt = 0x803B88ACu; off = 0x298; }
        else if (CI(0x80094FC4u, "i", "func_80094FC4", 1, A(s0)) != 0) { fmt = 0x803B88B4u; off = 0x2A4; }
        else {
            u32 a1 = list_find(pp_ld_u32(0x8012E6E0u), 8, s0);
            u32 a0 = list_find(pp_ld_u32(0x80152028u), 4, s0);
            if (a1 != 0 || a0 != 0) { fmt = 0x803B88BCu; off = 0x27C; }
            else if (CI(0x800A3518u, "i", "func_800A3518", 1, A(s0)) != 0 &&
                     !(CI(0x800A35BCu, "i", "func_800A35BC", 1, A(s0)) < pp_ld_u8(0x803BA7EBu))) { fmt = 0x803B88C4u; off = 0x278; }
            else { fmt = 0x803B88CCu; off = 0x284; }
        }
        CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(s1), A(fmt), A(pp_ld_u32(pp_ld_u32(G + 4) + off)));
        x = spdh_y(s1, 0xA0);
        a3 = (s32)s0 == pp_ld_s16(CTRL) ? 1u : 0u;
        CV(0x800B71D4u, "iii", "state_utility", 3, A(x), A((u32)(s32)(s16)(s3 - a3 + 0xC)), A(s1));
        s0 = s5;
        s6 += 0x10;
        s3 += 0x24;
    } while (s5 != 4);
}

/* the message panel of pages 3 / 4: buffer buf, first string +o1, joiner j */
static void msg_panel(u32 buf, u32 o1, u32 j)
{
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(buf), A(pp_ld_u32(pp_ld_u32(STRS) + o1)));
    CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(buf), A(j));
    CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(buf), A(pp_ld_u32(pp_ld_u32(STRS) + 0x198)));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(1), A(1));
    u32 sp = pp_sp;
    pp_st_u32(sp + 0x18, buf);
    pp_st_u32(sp + 0x10, 0xFFFFFFFFu);
    pp_st_u32(sp + 0x14, 0);
    CV(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, A(0xA0), A(0x82), A(0x12C), A(0xA0), A(0xFFFFFFFFu), A(0), A(buf));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
}

/* ---- 0x803A7918 --------------------------------------------------------------------------------- */
s32 fe_pak_draw(u32 a0)
{
    PP_FRAME_ROM(fp, 0x260);
    pp_st_u32(fp + 0x260, a0);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xD));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0xC));
    u32 x = spdh_y(pp_ld_u32(pp_ld_u32(STRS) + 0x274), 0xA0);
    CV(0x800B71D4u, "iii", "state_utility", 3, A(x), A(0xA), A(pp_ld_u32(pp_ld_u32(STRS) + 0x274)));
    if (pp_ld_s8(DRAWON) != 0) {
        u32 pg = pp_ld_u32(PAGE);
        if (pg < 5) switch (pg) {
        case 0: CV(0x803A7620u, "", "fe_pak_draw_ctrls", 0); break;   /* separate ROM functions: through pp_call */
        case 1: CV(0x803A7180u, "", "fe_pak_draw_notes", 0); break;
        case 2: CV(0x803A6F2Cu, "", "func_803A6F2C", 0); break;
        case 3: msg_panel(fp + 0x158, 0x1A8, 0x803B8904u); break;
        default: msg_panel(fp + 0x50, 0x29C, 0x803B8908u); break;
        }
    }
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

/* ---- 0x800D510C --------------------------------------------------------------------------------- */
void ghost_race_setup_port(void)
{
    PP_FRAME_ROM(fp, 0x40);
    (void)fp;
    u32 mode = pp_ld_u32(0x8014A110u);
    pp_st_u32(0x80140800u, 0);
    if (mode != 2) return;
    pp_st_u8(0x80114738u, 1);
    s32 a1 = pp_ld_s16(0x8014A108u);
    u32 s4 = 0x80152698u;
    s32 s3 = 0;
    if (a1 > 0) {
        do {
            u32 v0 = pp_ld_u32(s4);
            if (v0 != 0) {
                u32 a0 = v0;
                pp_st_u32(s4, 0);
                pp_st_s16(0x8014A250u + (u32)s3 * 0x808u + 0x71C, 0);
                u32 s2 = pp_ld_u32(pp_ld_u32(pp_ld_u32(a0) + 0x28));
                u32 pl = 0x80152818u + (u32)s3 * 0x3B8u;
                s8 v1 = pp_ld_s8(s2 + 5);
                if (v1 < 0) {
                    pp_st_s8(s2 + 5, 0);
                    if (pp_ld_s8(pl + 0xEF) != 0) {
                        f32 f4 = pp_ld_f32(pl + 0xF0);
                        u32 t7 = pp_ld_u32(s2 + 0x50);
                        pp_st_f32(s2 + 0x38, f4);
                        pp_st_u32(s2 + 0x54, t7);
                        pp_st_u32(0x80140800u, s2);
                    } else {
                        u32 s0 = pp_ld_u32(s2 + 0x4C);
                        CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x80152770u), A(0), A(1));
                        /* heap free (buffer, tag): C args map to ROM a1, a2 (gamecore/ported/test/ipa_maps.txt);
                         * passing (0, s0) freed address 0 in production (ghost race fault at 0x1C, batch 14) */
                        CV(0x80095FD8u, "ii", "audio_reverb_update", 2, A(s0), A(0));
                        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80152770u), A(0), A(0));
                        pp_st_u32(s2 + 0x4C, 0);
                    }
                    a1 = pp_ld_s16(0x8014A108u);
                } else if (v1 > 0) {
                    CV(0x800CBE8Cu, "i", "menu_transition", 1, A(a0));
                    a1 = pp_ld_s16(0x8014A108u);
                }
            }
            s3++;
            s4 += 4;
        } while (s3 < a1);
    }
    pp_st_s16(0x8014A108u, 1);
    pp_st_u8(0x80114738u, 0);
}

/* ---- 0x800A2378 --------------------------------------------------------------------------------- */
s32 maxpath_zero_controls(u32 a0, u32 a1)
{
    PP_FRAME_ROM(fp, 0x58);
    s8 t6 = pp_ld_s8(0x8011194Cu);
    pp_st_u32(fp + 0x58, a0);
    pp_st_u32(fp + 0x5C, a1);
    if (t6 == 0) {
        pp_st_u8(0x8011194Cu, 1);
        CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x801497D0u), A(0x801527E4u), A(1));
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
    }
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x801497D0u), A(fp + 0x4C), A(1));
    u32 a2 = pp_ld_u32(fp + 0x58);
    pp_st_u8(0x80144030u + pp_ld_u8(pp_ld_u32(a2) + 0x10) * 0x304u + 7, 1);
    pp_st_u8(0x80144030u + pp_ld_u8(pp_ld_u32(a2) + 0x10) * 0x304u + 8, 0);
    pp_st_u32(fp + 4, pp_ld_u32(fp + 0x5C));
    /* 0x800A1F18: a2 = the handle, the mode in this frame's word sp+4 (read by the callee as its sp+0x74); a0 / a1
     * (0x304 from the multiply, sp+0x4C from osRecvMesg in the ROM) are not read by the callee. Called with the
     * callee's own interface (handle, mode); the IPA map `800A1F18 a2,sp+4` places them for the ROM (docs/117) */
    u32 v = CI(0x800A1F18u, "ii", "track_data_decompress", 2, A(a2), A(pp_ld_u32(fp + 4)));
    u32 t0 = pp_ld_u32(fp + 0x58);
    pp_st_u8(0x80144030u + pp_ld_u8(pp_ld_u32(t0) + 0x10) * 0x304u + 8, (u8)v);
    pp_st_u8(0x80144030u + pp_ld_u8(pp_ld_u32(t0) + 0x10) * 0x304u + 7, 0);
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
    return pp_ld_s8(0x80144038u + pp_ld_u8(pp_ld_u32(pp_ld_u32(fp + 0x58)) + 0x10) * 0x304u);
}

/* ---- 0x800A1C6C pak_dirty_next (final pass lane H, docs/117) -------------------------------------------------
 * Leaf, implicit interface (IPA): a0 = file handle, a1 = run length out, t1 = file offset out, t2 = RAM pointer
 * out (callers 0x800A1FA4 / 0x800A216C in 0x800A1F18). The note object o = *handle: o+0x48 -> {u32 buf},
 * o+0x40 = file size (the dirty bitmap follows the image at buf + size, one bit per 32-byte block), o+0x10 /
 * o+0x11 = controller / note, u16 0x80144030 + 0x304 ctrl + 0x28 note + 0x88 = bitmap bytes. Finds the first
 * run of set bits; returns 1 with *a1 = its length in bytes (and *t1 / *t2 its offset / address), else 0.
 * Every word is re-read from the mirror where the ROM re-reads it (the outputs could alias the bitmap). The ROM
 * also clobbers s0 (= 8), which no caller reads. */
s32 pak_dirty_next_port(u32 a0, u32 a1, u32 t1, u32 t2)
{
    u32 v1 = pp_ld_u32(a0);
    if (pp_ld_u32(v1 + 0x48) == 0) return 0;
    pp_st_u32(a1, 0);
    u32 a3 = pp_ld_u32(pp_ld_u32(v1 + 0x48)) + pp_ld_u32(v1 + 0x40);
    u32 v0 = 0;
#define PAKSLOT(o) (0x80144030u + pp_ld_u8((o) + 0x10) * 0x304u + pp_ld_u8((o) + 0x11) * 0x28u)
    if (pp_ld_u16(PAKSLOT(v1) + 0x88) != 0) {
        u32 a2 = 0;
        do {
            u32 a0b = 0;
            if (pp_ld_u8(a3) != 0) {
                do {
                    u32 t0 = pp_ld_u32(a1);
                    if (pp_ld_u8(a3) & (1u << a0b)) {
                        if (t0 == 0) {
                            u32 off = ((a2 << 3) + a0b) << 5;
                            pp_st_u32(t1, off);
                            pp_st_u32(t2, off + pp_ld_u32(pp_ld_u32(v1 + 0x48)));
                            pp_st_u32(a1, 1);
                        } else {
                            pp_st_u32(a1, t0 + 1);
                        }
                    } else if (t0 != 0) {
                        v0 = 1;
                        break;
                    }
                    a0b++;
                } while (a0b != 8);
                if (v0 != 0) break;
            }
            a2++;
            a3++;
        } while (a2 < pp_ld_u16(PAKSLOT(v1) + 0x88));
    }
#undef PAKSLOT
    u32 n = pp_ld_u32(a1) << 5;
    pp_st_u32(a1, n);
    return n != 0;
}

/* ---- 0x800A1DD4 pak_dirty_mark (final pass lane H, docs/117) -------------------------------------------------
 * Leaf, implicit interface (IPA): a0 = file handle, a1 = RAM address, a2 = length, t3 = set (!= 0) / clear;
 * marks the 32-byte blocks [a1 - buf, a1 + a2 - buf - 1] in the bitmap at buf + size. The three range tests
 * against [buf, buf + size) select the same bitmap address on every path (only the re-reads differ). */
void pak_dirty_mark_port(u32 a0, u32 a1, u32 a2, u32 t3)
{
    u32 o = pp_ld_u32(a0);
    u32 buf = pp_ld_u32(pp_ld_u32(o + 0x48));
    u32 bm;
    if (a1 < buf) {
        bm = buf + pp_ld_u32(o + 0x40);
    } else {
        bm = buf + pp_ld_u32(o + 0x40);
        if (!(a1 < bm)) bm = buf + pp_ld_u32(o + 0x40);
    }
    u32 last = (a1 + a2 - buf - 1u) >> 5;
    u32 k = (a1 - buf) >> 5;
    if (last < k) return;
    do {
        u32 p = (k >> 3) + bm;
        if (t3 != 0) pp_st_u8(p, (u8)(pp_ld_u8(p) | (1u << (k & 7))));
        else pp_st_u8(p, (u8)(pp_ld_u8(p) & ~(1u << (k & 7))));
        k++;
    } while (!(last < k));
}

/* ---- 0x800A1F18 track_data_decompress = the pak note flush (final pass lane H, docs/117) --------------------
 * Implicit interface (IPA): a2 = file handle, the mode in the caller's outgoing word sp+4 (this frame's sp+0x74);
 * a0 / a1 are not read. Frame 0x70; the ROM also uses s0..s7 / fp without saving them (no caller reads them).
 * handle 0: 1. Note object o = *handle, controller c = o+0x10, note n = o+0x11, record r = 0x80144030 + 0x304 c,
 * note slot r + 0x28 n: slot byte +0x85 (dirty) 0 -> 1. Else osWritebackDCache (image, size), then for each dirty
 * run (0x800A1C6C: length sp+0x58, offset sp+0x54, address sp+0x5C): osWritebackDCache (address, length),
 * osPfsReadWriteFile (r+0xC, n, PFS_WRITE, offset, length, address); success -> 0x800A1DD4 clears the run, next run;
 * no run left -> slot +0x85 = 0, 0x800A1BB4 (c), return 1. An error e: r+0x74 = 0x800A1E94 (e); mode != 0 -> return 0
 * at once; mode 0 -> r+0x74 = 3 (no pak: r+6, or r+1 set and r+9 clear) / 2 (r+1 clear) / kept, unlock the pak
 * queue 0x801497D0, call the error callback *0x80144008 (c, r+0x74, 0, 0, &retry sp+0x63, sp+0x62, 0) with the
 * byte 0x8011EAE8 = c around it (-1 after), re-lock (creating the queue on first use, s8 0x8011194C); retry set ->
 * write the same run again; else slot +0x85 = 0, 0x800A1BB4 (c), return 0. */
s32 track_data_decompress_port(u32 a2, u32 mode)
{
    PP_FRAME_ROM(fp, 0x70);
    if (a2 == 0) return 1;
    u32 o = pp_ld_u32(a2);
    u32 s6 = pp_ld_u8(o + 0x10), a3 = pp_ld_u8(o + 0x11);
    u32 v1 = pp_ld_u32(o + 0x48);
    u32 t0 = 0x80144030u + s6 * 0x304u + a3 * 0x28u;
    if (pp_ld_s8(t0 + 0x85) == 0) return 1;
    u32 img = pp_ld_u32(v1);
    pp_st_u32(fp + 0x30, t0);
    pp_st_u32(fp + 0x64, a3);
    pp_st_u32(fp + 0x70, a2);
    CV(0x80007CA0u, "ii", "osWritebackDCache", 2, A(img), A(pp_ld_u32(o + 0x40)));
    u32 v = CI(0x800A1C6Cu, "iiii", "func_800A1C6C", 4, A(pp_ld_u32(fp + 0x70)), A(fp + 0x58), A(fp + 0x54), A(fp + 0x5C));
    if (v == 0) {
        pp_st_u8(pp_ld_u32(fp + 0x30) + 0x85, 0);
        CV(0x800A1BB4u, "i", "func_800A1BB4", 1, A(s6));
        return 1;
    }
    u32 s1 = 0x80144030u + s6 * 0x304u;
    pp_st_u32(fp + 0x2C, s1 + 0xC);
    for (;;) {
        CV(0x80007CA0u, "ii", "osWritebackDCache", 2, A(pp_ld_u32(fp + 0x5C)), A(pp_ld_u32(fp + 0x58)));
        for (;;) {
            s32 e = (s32)CI(0x8000AEC4u, "iiiiii", "osPfsReadWriteFile", 6, A(pp_ld_u32(fp + 0x2C)), A(pp_ld_u32(fp + 0x64)),
                            A(1), A(pp_ld_u32(fp + 0x54)), A(pp_ld_u32(fp + 0x58)), A(pp_ld_u32(fp + 0x5C)));
            if (e == 0) break;
            u32 m = CI(0x800A1E94u, "i", "func_800A1E94", 1, A((u32)e));
            pp_st_u32(s1 + 0x74, m);
            if (mode == 0) {
                if (pp_ld_s8(s1 + 6) != 0) {
                    pp_st_u32(s1 + 0x74, 3);
                } else if (pp_ld_s8(s1 + 1) != 0 && pp_ld_s8(s1 + 9) == 0) {
                    pp_st_u32(s1 + 0x74, 3);
                } else if (pp_ld_s8(s1 + 1) == 0) {
                    pp_st_u32(s1 + 0x74, 2);
                }
                CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
                u32 cb = pp_ld_u32(0x80144008u);
                pp_st_u8(0x8011EAE8u, (u8)s6);
                CI(cb, "iiiiiii", "pak_error_callback", 7, A(s6), A(pp_ld_u32(s1 + 0x74)), A(0), A(0), A(fp + 0x63), A(fp + 0x62), A(0));
                s8 t7 = pp_ld_s8(0x8011194Cu);
                pp_st_u8(0x8011EAE8u, 0xFF);
                if (t7 == 0) {
                    pp_st_u8(0x8011194Cu, 1);
                    CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x801497D0u), A(0x801527E4u), A(1));
                    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
                }
                CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x801497D0u), A(fp + 0x3C), A(1));
                if (pp_ld_s8(fp + 0x63) != 0) continue;
            }
            if (mode == 0) {
                pp_st_u8(pp_ld_u32(fp + 0x30) + 0x85, 0);
                CV(0x800A1BB4u, "i", "func_800A1BB4", 1, A(s6));
            }
            return 0;
        }
        CV(0x800A1DD4u, "iiii", "func_800A1DD4", 4, A(pp_ld_u32(fp + 0x70)), A(pp_ld_u32(fp + 0x5C)), A(pp_ld_u32(fp + 0x58)), A(0));
        v = CI(0x800A1C6Cu, "iiii", "func_800A1C6C", 4, A(pp_ld_u32(fp + 0x70)), A(fp + 0x58), A(fp + 0x54), A(fp + 0x5C));
        if (v == 0) break;
    }
    pp_st_u8(pp_ld_u32(fp + 0x30) + 0x85, 0);
    CV(0x800A1BB4u, "i", "func_800A1BB4", 1, A(s6));
    return 1;
}

/* ---- 0x800DE20C save_settings = the modal pak message box (final pass lane H, docs/117) ---------------------
 * o32 (a0 box, a1 mode, a2 / a3 unused, args 5..7 = control_settings' pad / edge / poll words), frame 0x98:
 * sound_control 0x800B37E8 (0, 0, 0x80116DBC, 1) -> sp+0x90; display_settings 0x800DDFAC (a0, a1, 10, 10, 300, 180);
 * per player (s16 0x80151AD0) 0x800A7428 saves the view into six sp arrays, 0x800A7480 (1000, 999, 0, 0, 0, 255, i)
 * hides it; then until control_settings 0x800DD4AC (a0, arg5, arg6, &done sp+0x97, arg7) sets done: osGetThreadPri
 * (0) == 7 -> game_mode_handler 0x800C9AE0 (), and unless mode is 10..13 0x800C813C (0, 0); then sound_stop (sp+0x90)
 * and 0x800A7480 restores every player's view from the arrays. */
void save_settings_port(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6)
{
    PP_FRAME_ROM(fp, 0x98);
    pp_st_u32(fp + 0xA0, a2);
    pp_st_u32(fp + 0x98, a0);
    pp_st_u32(fp + 0xA4, a3);
    pp_st_u8(fp + 0x97, 0);
    pp_st_u32(fp + 0x90, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x80116DBCu), A(1)));
    CV(0x800DDFACu, "iiiiii", "display_settings", 6, A(pp_ld_u32(fp + 0x98)), A(a1), A(10), A(10), A(300), A(180));
    s32 i = 0;
    if (pp_ld_s16(0x80151AD0u) > 0) {
        do {
            CV(0x800A7428u, "iiiiiii", "func_800A7428", 7, A(fp + 0x88 + 2 * i), A(fp + 0x80 + 2 * i), A(fp + 0x7C + i),
               A(fp + 0x78 + i), A(fp + 0x74 + i), A(fp + 0x70 + i), A((u32)i));
            CV(0x800A7480u, "iiiiiii", "func_800A7480", 7, A(1000), A(999), A(0), A(0), A(0), A(255), A((u32)i));
            i++;
        } while (i < pp_ld_s16(0x80151AD0u));
        i = 0;
    }
    while (pp_ld_s8(fp + 0x97) == 0) {
        if ((s32)CI(0x8000BE50u, "i", "osGetThreadPri", 1, A(0)) == 7)
            CV(0x800C9AE0u, "", "game_mode_handler", 0);
        if (a1 != 11 && a1 != 12 && a1 != 13 && a1 != 10)
            CV(0x800C813Cu, "ii", "func_800C813C", 2, A(0), A(0));
        CV(0x800DD4ACu, "iiiii", "control_settings", 5, A(pp_ld_u32(fp + 0x98)), A(a4), A(a5), A(fp + 0x97), A(a6));
    }
    CV(0x800B358Cu, "i", "sound_stop", 1, A(pp_ld_u32(fp + 0x90)));
    if (pp_ld_s16(0x80151AD0u) > 0) {
        do {
            CV(0x800A7480u, "iiiiiii", "func_800A7480", 7, A((u32)(s32)pp_ld_s16(fp + 0x88 + 2 * i)),
               A((u32)(s32)pp_ld_s16(fp + 0x80 + 2 * i)), A(pp_ld_u8(fp + 0x7C + i)), A(pp_ld_u8(fp + 0x78 + i)),
               A(pp_ld_u8(fp + 0x74 + i)), A(pp_ld_u8(fp + 0x70 + i)), A((u32)i));
            i++;
        } while (i < pp_ld_s16(0x80151AD0u));
    }
}

/* ---- 0x800CD104 ghost note create (final pass lane H, docs/117) ----------------------------------------------
 * o32 (a0 controller, a1 name), frame 0xE0, returns the slot record pointer or 0. Builds the note name in sp+0xB8
 * (17 bytes cleared by 0x80002790; the 9-byte prefix 0x801211F8; up to 6 name characters, A-Z 0-9 . : ! @ * - = '
 * and space kept, any other byte -> '*'); from the second try on, the try number s2 is printed (sprintf
 * 0x80004990 (sp+0x88, 0x80121204, 5, s2)) and its digits written over the name tail (leading '0's only over
 * empty name bytes). A note of that name and the extension 0x801211DC already in the controller's list
 * (0x80144D60 + 16 a0, +8; strcmp 0x8008AD04 on +0x12 / +0x35) -> next try. Then track_process_main 0x800A2D4C
 * (a0, name, 0x801211E0, 0x810, 0x3544, 'NRUE') opens / creates the note (0 -> return 0); the controller /
 * note slot (0x8013C128 + 64 c + 4 n) gets its record 0x8013E5D8 + 0x300 c + 0x30 n, which is filled (handle, the
 * callbacks 0x80094C28 / 0x800949D4 into the note object, the file header: frame counter, flags, name copy,
 * 0x800B466C checksum), written (0x800A2504, MaxPathZeroControls, 0x800A21A4) and inserted into the sorted
 * list 0x8012E6D8 (0x80091FBC) before the first entry whose name +0x14 compares greater. */
u32 ghost_note_create_port(u32 a0, u32 a1)
{
    PP_FRAME_ROM(fp, 0xE0);
    pp_st_u32(fp + 0xE0, a0);
    pp_st_u32(fp + 0x58, 0x80144D60u + (a0 << 4));
    const u32 nm = fp + 0xB8, s6 = 0x801211DCu;
    u32 s0 = 0, s2 = 0;
    for (;;) {
        CV(0x80002790u, "iii", "memset", 3, A(nm), A(0), A(0x11));
        for (u32 k = 0; k < 9; k++) pp_st_u8(nm + k, pp_ld_u8(0x801211F8u + k));
        u32 p = a1;
        do {
            u32 c = pp_ld_u8(p);
            if (c == 0) break;
            int ok = ((s32)c >= 0x41 && (s32)c < 0x5B) || ((s32)c >= 0x30 && (s32)c < 0x3A) || c == 0x2E || c == 0x3A ||
                     c == 0x21 || c == 0x40 || c == 0x2A || c == 0x2D || c == 0x3D || c == 0x27 || c == 0x20;
            pp_st_u8(nm + s0 + 8, (u8)(ok ? c : 0x2A));
            s0++;
            p++;
        } while ((s32)s0 < 6);
        if ((s32)s2 > 0) {
            CI(0x80004990u, "iiii", "sprintf", 4, A(fp + 0x88), A(0x80121204u), A(5), A(s2));
            s32 k = 4;
            u32 q = fp + 0x8C;
            do {
                s32 n = 4 - k;
                s32 pw = 1;
                while (n != 0) { pw *= 10; n--; }
                if (!((s32)s2 < pw) || pp_ld_u8(q) != 0x30 || pp_ld_u8(nm + k + 9) == 0)
                    pp_st_u8(fp + 0xC1 + k, pp_ld_u8(q));
                k--;
                q--;
            } while (k >= 0);
        }
        s0 = pp_ld_u32(pp_ld_u32(fp + 0x58) + 8);
        while (s0 != 0) {
            if ((s32)CI(0x8008AD04u, "ii", "strcmp", 2, A(pp_ld_u32(s0) + 0x12), A(nm)) == 0 &&
                (s32)CI(0x8008AD04u, "ii", "strcmp", 2, A(pp_ld_u32(s0) + 0x35), A(s6)) == 0)
                break;
            s0 = pp_ld_u32(pp_ld_u32(s0));
        }
        s2++;
        if (s0 == 0) break;
        s0 = 0;
    }
    u32 a3 = CI(0x800A2D4Cu, "iiiiii", "track_process_main", 6, A(pp_ld_u32(fp + 0xE0)), A(nm), A(0x801211E0u), A(0x810),
                A(0x3544), A(0x4E525545u));
    if (a3 == 0) return 0;
    u32 o = pp_ld_u32(a3);
    u32 c = pp_ld_u8(o + 0x10), n = pp_ld_u8(o + 0x11);
    u32 s5 = 0x8013C128u + (c << 6) + (n << 2);
    u32 rec = 0x8013E5D8u + c * 0x300u + n * 0x30u;
    pp_st_u32(s5, rec);
    u32 img = pp_ld_u32(pp_ld_u32(a3) + 0x48);
    pp_st_u32(rec + 0x2C, img);
    s0 = pp_ld_u32(img);
    pp_st_u32(fp + 0xDC, s5);
    pp_st_u32(fp + 0xCC, a3);
    pp_st_u32(fp + 0xD0, s0);
    /* 0x800CCCCC (the new profile's defaults) reads the slot from s5 (IPA map `800CCCCC s5`); it was called with no
     * argument, so its port read slot 0 and faulted (cleanup lane C4, docs/125) */
    CV(0x800CCCCCu, "i", "func_800CCCCC", 1, A(s5));
    a3 = pp_ld_u32(fp + 0xCC);
    s0 = pp_ld_u32(fp + 0xD0);
    u32 s3 = pp_ld_u32(fp + 0xDC);
    pp_st_u32(rec + 8, a3);
    pp_st_u32(pp_ld_u32(a3) + 8, 0x80094C28u);
    pp_st_u32(pp_ld_u32(pp_ld_u32(rec + 8)) + 0xC, 0x800949D4u);
    pp_st_u32(s0 + 4, pp_ld_u32(0x8002EB64u));
    pp_st_u32(s0 + 8, (s3 << 3) | pp_ld_u32(fp + 0xE0));
    CV(0x800A473Cu, "ii", "func_800A473C", 2, A(s0 + 0xD), A(a1));
    pp_st_u32(s0, CI(0x800B466Cu, "ii", "func_800B466C", 2, A(s0 + 4), A(0x18)));
    u32 s2n = rec + 0x14;
    CV(0x80007C68u, "iii", "bcopy", 3, A(s2n), A(s0 + 0xD), A(0xD));
    CV(0x80007C68u, "iii", "bcopy", 3, A(rec + 0xC), A(s0 + 4), A(8));
    CV(0x800A2504u, "iii", "func_800A2504", 3, A(pp_ld_u32(rec + 8)), A(s0), A(0x810));
    CI(0x800A2378u, "ii", "MaxPathZeroControls", 2, A(pp_ld_u32(rec + 8)), A(0));
    CV(0x800A21A4u, "ii", "track_collision_setup", 2, A(pp_ld_u8(pp_ld_u32(pp_ld_u32(rec + 8)) + 0x10)), A(1));
    s0 = pp_ld_u32(0x8012E6D8u + 8);
    while (s0 != 0) {
        if ((s32)CI(0x8008AD04u, "ii", "strcmp", 2, A(pp_ld_u32(s0) + 0x14), A(s2n)) > 0) break;
        s0 = pp_ld_u32(pp_ld_u32(s0));
    }
    CV(0x80091FBCu, "iii", "func_80091FBC", 3, A(0x8012E6D8u), A(s3), A(s0));
    return s3;
}

/* ---- 0x800CC040 ghost record save (final pass lane H, docs/117) ----------------------------------------------
 * o32 (a0 controller, a1 the name record handle, a2 the ghost list node handle, a3 discard), frame 0xB8, returns
 * 1 / 0. The ghost g = *(*(*a2) + 0x28). a3 != 0: release g's buffer (0x800CB748 (g, g + 0x58)) and its replay
 * (0x80095FD8 under the lock queue 0x80152770), *a2 = 0, 1. Else an older ghost on the pak of the same track /
 * car / name / mode (list 0x80152028: record +0xA name, +0x18 / +0x1C, +8 / +9 against g +0x16, +0x28 / +0x2C, +6 /
 * +7, its note on controller a0) is removed first (table 0x80152698[4] slot cleared; 0x800CBF2C (s1 = node, s0 = s3 =
 * 0); its buffer released and its note deleted by AdjustSpeed 0x800A2680). Then the note "<name> <track+1><ext>"
 * (sprintf 0x80004990 (sp+0x90, 0x801211E4, name, track + 1, 0x801211EC / 0x801211F0)) is created by
 * track_process_main 0x800A2D4C (0 -> return 0) with the ghost's size (0x8009731C), the ghost copied into the note
 * image, the replay freed under the lock, written (0x800A2504, MaxPathZeroControls, 0x800A21A4), 0x800A25C0, and the
 * record (+0x24 / +0x28 cleared) inserted into the time-sorted list 0x80152020 (0x80091FBC) before the first slower
 * entry (+0x20). */
u32 ghost_record_save_port(u32 a0, u32 a1, u32 a2, u32 a3)
{
    PP_FRAME_ROM(fp, 0xB8);
    pp_st_u32(fp + 0xB8, a0);
    pp_st_u32(fp + 0xBC, a1);
    pp_st_u32(fp + 0xC0, a2);
    u32 v0 = pp_ld_u32(a2);
    u32 s5 = pp_ld_u32(pp_ld_u32(v0 + 0x28));
    u32 s4;
    if (a3 != 0) {
        CV(0x800CB748u, "ii", "func_800CB748", 2, A(s5), A(s5 + 0x58));
        s4 = pp_ld_u32(pp_ld_u32(pp_ld_u32(fp + 0xC0)) + 0x28);
        CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x80152770u), A(0), A(1));
        CV(0x80095FD8u, "ii", "func_80095FD8", 2, A(s4), A(0));
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80152770u), A(0), A(0));
        pp_st_u32(pp_ld_u32(fp + 0xC0), 0);
        return 1;
    }
    u32 n = pp_ld_u32(0x80152028u);
    if (n == 0) {
        s4 = v0;
    } else {
        int done = 0;
        do {
            s4 = pp_ld_u32(n);
            if (pp_ld_u32(fp + 0xB8) == pp_ld_u8(pp_ld_u32(pp_ld_u32(s4 + 4)) + 0x10)) {
                pp_st_u32(fp + 0xB0, n);
                if ((s32)CI(0x8008AD04u, "ii", "strcmp", 2, A(s4 + 0xA), A(s5 + 0x16)) == 0 &&
                    pp_ld_u32(s4 + 0x18) == pp_ld_u32(s5 + 0x28) && pp_ld_u32(s4 + 0x1C) == pp_ld_u32(s5 + 0x2C) &&
                    pp_ld_s8(s5 + 6) == pp_ld_s8(s4 + 8) && pp_ld_u8(s5 + 7) == pp_ld_u8(s4 + 9)) {
                    n = pp_ld_u32(fp + 0xB0);
                    for (u32 p = 0x80152698u; p != 0x801526A8u; p += 4)
                        if (n == pp_ld_u32(p)) { pp_st_u32(p, 0); break; }
                    pp_st_u32(fp + 0xB0, n);
                    if (CI(0x800CBF2Cu, "iii", "func_800CBF2C", 3, A(n), A(0), A(0)) != 0) {
                        u32 g = pp_ld_u32(pp_ld_u32(s4 + 0x28));
                        pp_st_u32(fp + 0xB0, pp_ld_u32(fp + 0xB0));
                        CV(0x800CB748u, "ii", "func_800CB748", 2, A(g), A(g + 0x58));
                        u32 h = pp_ld_u32(pp_ld_u32(pp_ld_u32(fp + 0xB0)) + 4);
                        if (h != 0) CV(0x800A2680u, "i", "AdjustSpeed", 1, A(h));
                    }
                    s4 = pp_ld_u32(pp_ld_u32(fp + 0xC0));
                    done = 1;
                    break;
                }
                n = pp_ld_u32(fp + 0xB0);
            }
            n = pp_ld_u32(s4);
        } while (n != 0);
        if (!done) s4 = pp_ld_u32(pp_ld_u32(fp + 0xC0));
    }
    pp_st_u32(fp + 0x84, CI(0x8009731Cu, "i", "func_8009731C", 1, A(pp_ld_u32(s4 + 0x28))));
    u32 ext = pp_ld_u8(s5 + 7) != 0 ? 0x801211ECu : 0x801211F0u;
    CI(0x80004990u, "iiiii", "sprintf", 5, A(fp + 0x90), A(0x801211E4u),
       A(pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(fp + 0xBC)) + 8)) + 0x12), A((u32)(pp_ld_s8(s5 + 6) + 1)), A(ext));
    s5 = CI(0x800A2D4Cu, "iiiiii", "track_process_main", 6, A(pp_ld_u32(fp + 0xB8)), A(fp + 0x90), A(0x801211F4u),
            A(pp_ld_u32(fp + 0x84)), A(0x3544), A(0x4E525545u));
    if (s5 == 0) return 0;
    pp_st_u32(s4 + 4, s5);
    pp_st_u32(pp_ld_u32(s5) + 8, 0x80094C28u);
    pp_st_u32(pp_ld_u32(pp_ld_u32(s4 + 4)) + 0xC, 0x800949D4u);
    CV(0x80007C68u, "iii", "bcopy", 3, A(pp_ld_u32(pp_ld_u32(pp_ld_u32(s5) + 0x48))), A(pp_ld_u32(pp_ld_u32(s4 + 0x28))),
       A(pp_ld_u32(fp + 0x84)));
    pp_st_u32(fp + 0x50, pp_ld_u32(s4 + 0x28));
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x80152770u), A(0), A(1));
    CV(0x80095FD8u, "ii", "func_80095FD8", 2, A(pp_ld_u32(fp + 0x50)), A(0));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x80152770u), A(0), A(0));
    u32 img = pp_ld_u32(pp_ld_u32(s5) + 0x48);
    pp_st_u32(s4 + 0x28, img);
    CV(0x800A2504u, "iii", "func_800A2504", 3, A(s5), A(pp_ld_u32(img)), A(pp_ld_u32(fp + 0x84)));
    CI(0x800A2378u, "ii", "MaxPathZeroControls", 2, A(s5), A(0));
    CV(0x800A21A4u, "ii", "track_collision_setup", 2, A(pp_ld_u32(fp + 0xB8)), A(1));
    CV(0x800A25C0u, "i", "func_800A25C0", 1, A(s5));
    pp_st_u32(s4 + 0x28, 0);
    pp_st_u32(s4 + 0x24, 0);
    n = pp_ld_u32(0x80152028u);
    if (n != 0) {
        f32 t = pp_ld_f32(s4 + 0x20);
        do {
            u32 r = pp_ld_u32(n);
            if (t < pp_ld_f32(r + 0x20)) break;
            n = pp_ld_u32(r);
        } while (n != 0);
    }
    CV(0x80091FBCu, "iii", "func_80091FBC", 3, A(0x80152020u), A(pp_ld_u32(fp + 0xC0)), A(n));
    return 1;
}

/* ---- 0x8010DCFC --------------------------------------------------------------------------------- */
void mines_object_hit(u32 a0)
{
    PP_FRAME_ROM(fp, 0x88);
    s32 t9 = pp_ld_s8(a0 + 0x5C);
    s32 t6 = pp_ld_s16(a0 + 0x10);
    s8 cone = pp_ld_s8(0x8013FECDu);
    u32 t0 = (u32)t6 * 48u + 0x80117530u;
    u32 a3 = (u32)t9 * 0x3B8u + 0x80152818u;
    u32 s0 = a0;
    if (cone != 0 && pp_ld_s16(t0 + 0x14) == 0xEC) {
        pp_st_u8(a3 + 0x35F, 1);
        CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(a0 + 0xC)), A(0), A(0xF));
        pp_st_u8(s0 + 4, (u8)(pp_ld_u8(s0 + 4) & 0xF9));
        return;
    }
    if (pp_ld_s8(0x8013FECCu) != 0 && pp_ld_s16(t0 + 0x14) == 0xEC) {
        CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 0xC)), A(0), A(0xF));
        u32 bits = 0x3ECCCCCDu; f32 f; memcpy(&f, &bits, 4);
        CV(0x800AF06Cu, "iifi", "save_write_data", 4, A(s0 + 0x44), A(0), pp_af(f), A(1));
        s32 t1 = pp_ld_s8(s0 + 0x5C);
        u32 v0 = (u32)t1 * 0x808u + 0x8014A250u;
        if (pp_ld_s8(v0 + 0x640) == 0) pp_st_u8(v0 + 0x640, 1);
        pp_st_u8(s0 + 4, (u8)(pp_ld_u8(s0 + 4) & 0xF9));
        return;
    }
    pp_st_u32(fp + 0x3C, a3);
    pp_st_u32(fp + 0x30, t0);
    u32 v1 = CI(0x80090284u, "", "func_80090284", 0);
    a3 = pp_ld_u32(fp + 0x3C);
    t0 = pp_ld_u32(fp + 0x30);
    if (v1 == 0) return;
    const f32 f0 = 0.125f;
    pp_st_s16(v1 + 4, 0);
    u32 t8 = pp_ld_u32(t0 + 0xC);
    pp_st_u32(v1 + 0xC, s0);
    pp_st_u32(v1 + 0x14, t8);
    pp_st_f32(v1 + 0x10, 5.0f);
    u32 b = pp_ld_u8(s0 + 4);
    u32 v0 = pp_ld_u32(s0 + 0x6C);
    pp_st_u8(s0 + 4, (u8)(b & 0xF9));
    u32 p = v0 + 0xC;
    pp_st_f32(p, pp_ld_f32(a3 + 0x14) * f0);
    pp_st_f32(p + 4, pp_ld_f32(a3 + 0x18) * f0);
    pp_st_f32(p + 8, pp_ld_f32(a3 + 0x1C) * f0);
    pp_st_u32(fp + 0x44, p);
    pp_st_u32(fp + 0x84, v1);
    pp_st_u32(fp + 0x40, v0);
    CV(0x8008B4C4u, "ii", "vector_normalize_length", 2, A(p), A(fp + 0x54));
    s32 kind = pp_ld_s16(s0 + 0x50);
    v1 = pp_ld_u32(fp + 0x84);
    p = pp_ld_u32(fp + 0x44);
    u32 a2 = pp_ld_u32(fp + 0x40);
    f32 add = (kind == 0x153 || kind == 0xED) ? 1.0f : 2.0f;
    pp_st_f32(p + 4, pp_ld_f32(p + 4) + add);
    pp_st_f32(a2 + 4, 12.0f);
    pp_st_f32(a2, 0.0f);
    pp_st_f32(a2 + 8, 15.0f);
    pp_st_u32(fp + 0x84, v1);
    CV(0x8008D6B0u, "ii", "math_utility", 2, A(fp + 0x54), A(s0 + 0x14));
    v1 = pp_ld_u32(fp + 0x84);
    pp_st_u32(v1, pp_ld_u32(0x801391F0u));
    pp_st_u32(0x801391F0u, v1);
    s32 t3 = pp_ld_s16(s0 + 0x10);
    CI(0x800FEA00u, "iiii", "stat_lap_split", 4, A(pp_ld_u32(0x8011754Cu + (u32)t3 * 48u)),
       A((u32)(s32)pp_ld_s8(s0 + 0x5C)), A(s0 + 0x38), A(2));
}

/* ---- 0x80001E58 --------------------------------------------------------------------------------- */
void apply_display_mode_port(void)
{
    PP_FRAME_ROM(fp, 0x18);
    (void)fp;
    CV(0x80006D40u, "i", "osViSetMode", 1, A(pp_ld_u32(0x8002EBFCu)));
}

/* ---- 0x803A6F2C (frame 0x140; batch 15 final lane F, docs/116): page 2 of fe_pak_draw, the delete-confirm panel.
 * The selected note (*0x803B9BC0): name (+0x12) -> sp+0x34, extension (+0x35) -> sp+0x24, joined by "." (0x803B8900)
 * when the extension is not empty; the question *(G[4] + 0x234) -> sp+0xB4 and *(G[4] + 0x238) appended to the
 * name; font 11, colour 1, h = 0x800B3F50 (); 0x800B669C (1, 1); the question centred at (0xA0, 0x82 - 3h), font 14,
 * the name at (0xA0, 0x82 - 2h); 0x800B669C (0, 3); YES / NO = LABEL(0x30, 1 / 0) at (0x800B7170 (YES, 0x91), 0x82 -
 * !conf) and (0xAF, 0x82 - !!conf), the chosen one in font 11 / colour 1, the other font 10 / colour 0x16 (conf = s8
 * 0x803B9BB8, re-read before every use). s0..s4 are the caller's registers, used unsaved (not observable). */
void fe_pak_draw_delete(void)
{
    PP_FRAME_ROM(fp, 0x140);
    pp_st_u8(fp + 0xB4, 0);
    u32 s1 = fp + 0x34, s2 = fp + 0x24, s4 = fp + 0xB4;
    CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s1), A(pp_ld_u32(pp_ld_u32(NOTE)) + 0x12));
    CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s2), A(pp_ld_u32(pp_ld_u32(NOTE)) + 0x35));
    if (pp_ld_u8(s2) != 0) {
        CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s1), A(0x803B8900u));
        CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s1), A(s2));
    }
    const u32 G = 0x8017A4E0u;
    CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s4), A(pp_ld_u32(pp_ld_u32(G + 4) + 0x234)));
    CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(s1), A(pp_ld_u32(pp_ld_u32(G + 4) + 0x238)));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    s32 h = (s32)CI(0x800B3F50u, "", "func_800B3F50", 0);
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(1), A(1));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(0xA0), A((u32)(s32)(s16)(0x82 - 3 * h)), A(s4));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xE));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(0xA0), A((u32)(s32)(s16)(0x82 - 2 * h)), A(s1));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    CI(0x800B42F0u, "i", "object_create", 1, A(pp_ld_s8(CONF) != 0 ? 0xBu : 0xAu));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_s8(CONF) != 0 ? 1u : 0x16u));
    u32 yes = pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x30) + 4);
    s32 x = (s32)CI(0x800B7170u, "ii", "func_800B7170", 2, A(yes), A(0x91));
    s32 d = pp_ld_s8(CONF) != 0 ? 0 : 1;
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)(0x82 - d)),
       A(pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x30) + 4)));
    CI(0x800B42F0u, "i", "object_create", 1, A(pp_ld_s8(CONF) != 0 ? 0xAu : 0xBu));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_s8(CONF) != 0 ? 0x16u : 1u));
    d = pp_ld_s8(CONF) != 0 ? 1 : 0;
    CV(0x800B71D4u, "iii", "state_utility", 3, A(0xAF), A((u32)(s32)(s16)(0x82 - d)),
       A(pp_ld_u32(pp_ld_u32(G + 0x10) + 4u * pp_ld_u16(pp_ld_u32(G + 0xC) + 0x30))));
}

/* ---- 0x8039A24C (frame 0x18; batch 15 final lane F, docs/116): the message-box callback fe_pak_screen hands to
 * control_settings 0x800DD4AC (5th argument): 1 when the channel a0 has a pak (s8 +0x30 of the channel record
 * 0x80144000 + 0x304 a0, read by 0x800A361C), else, only while the message box 0x803B46B4 is 2, 1 when +0x35
 * (0x800A35F8) is non-zero; 0 otherwise. a0 is spilled to the caller's home slot (sp+0x18). */
s32 fe_pak_box_cb(s32 a0)
{
    PP_FRAME_ROM(fp, 0x18);
    pp_st_u32(fp + 0x18, (u32)a0);
    if (CI(0x800A361Cu, "i", "func_800A361C", 1, A((u32)a0)) != 0) return 1;
    if (pp_ld_s32(MSGBOX) != 2) return 0;
    if (CI(0x800A35F8u, "i", "func_800A35F8", 1, A(pp_ld_u32(fp + 0x18))) == 0) return 0;
    return 1;
}

/* ---- 0x800A2D4C track_process_main = the pak note open / create (cleanup lane C4, docs/125) ---------------------
 * o32 (a0 controller, a1 note name, a2 extension, a3 size in bytes, args 5 / 6 = company / game code at the caller's
 * sp+0x10 / +0x14), frame 0x118, returns the note handle (a node of the free list 0x801460E0) or 0. ("track_process_main"
 * is a historical name.) Under the pak lock queue 0x801497D0 (created + primed once, s8 0x8011194C): the name and the
 * extension to pak font codes (0x800A150C, sp+0x100 / sp+0xFC); controller record r = 0x80144030 + 0x304 c, pfs = r+0xC.
 * osPfsAllocateFile 0x8000A970 (pfs, company & 0xFFFF, game, name, ext, size rounded up to 256, &note sp+0x110) until it
 * succeeds: an error e -> r+0x74 = 0x800A1E94 (e), unlock, the error callback *0x80144008 (c, r+0x74, pages, 0, &retry
 * sp+0xFB, sp+0xFA, r+0x74 == 3 ? 0 : 0x8008A6A4) with the byte 0x8011EAE8 = c around it (-1 after); r+0x74 neither 3
 * nor r+1 set -> return 0 unlocked; else re-lock; r+0x74 == 8 (note exists) and retry -> find the slot (r + 0x28 k, k < 16)
 * of the same name / ext / game / company: none -> allocate again; found -> unlock, delete its open handle on the
 * controller list 0x80144D60 + 16 c (0x800A2680 on the node whose note byte +0x11 is k), re-lock; then retry unless
 * r+0x74 == 6 (retry byte cleared) -> unlock, 0. Allocated: osPfsFreeBlocks 0x8000B240 (pfs, r+0x78), osPfsFileState
 * 0x8000A520 (pfs, note, slot +0x8C) until it succeeds with a non-zero size (error -> the callback as above with
 * 0x8008A6A4, r+1 clear -> slot size = 0, return 0 unlocked; retry -> again; else unlock, size = 0, 0). Opened: the node
 * from the free list (0x8009211C), its object: +8 / +0xC = 0, +0x10 / +0x11 = controller / note, +0x40 size, +0x44
 * pages, slot +0x88 = bitmap bytes, +0x48 = 0x800974EC (0, size + bitmap) (image cleared, bitmap set to 0xFF), slot
 * +0x84..+0x86 = 0, the name / ext back to ASCII (0x800A1644) into +0x12 / +0x35, linked on the controller list
 * (0x800A2D0C; its a0 is not read), unlock, return the node. */
static void tpm_lock(u32 msg)
{
    if (pp_ld_s8(0x8011194Cu) == 0) {
        pp_st_u8(0x8011194Cu, 1);
        CV(0x80006A00u, "iii", "osCreateMesgQueue", 3, A(0x801497D0u), A(0x801527E4u), A(1));
        CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
    }
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x801497D0u), A(msg), A(1));
}

static void tpm_unlock(void)
{
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
}

u32 track_process_main_port(u32 a0, u32 a1, u32 a2, u32 a3, u32 a4, u32 a5)
{
    PP_FRAME_ROM(fp, 0x118);
    pp_st_u32(fp + 0x118, a0);
    tpm_lock(fp + 0xDC);
    const u32 nm = fp + 0x100, ex = fp + 0xFC;
    CV(0x800A150Cu, "iii", "func_800A150C", 3, A(nm), A(a1), A(0x10));
    CV(0x800A150Cu, "iii", "func_800A150C", 3, A(ex), A(a2), A(4));
    const u32 rec = 0x80144030u + pp_ld_u32(fp + 0x118) * 0x304u;
    const u32 s5 = a4, game = a5;
    u32 rnd = a3 + 0xFFu;
    pp_st_u32(fp + 0x64, s5 & 0xFFFFu);
    pp_st_u32(fp + 0x68, rec + 0xC);
    pp_st_u32(fp + 0x5C, rnd & ~0xFFu);
    pp_st_u32(fp + 0x60, rnd);
    for (;;) {
        s32 e = (s32)CI(0x8000A970u, "iiiiiii", "osPfsAllocateFile", 7, A(pp_ld_u32(fp + 0x68)), A(pp_ld_u32(fp + 0x64)),
                        A(game), A(nm), A(ex), A(pp_ld_u32(fp + 0x5C)), A(fp + 0x110));
        if (e == 0) break;
        u32 pages = pp_ld_u32(fp + 0x60) >> 8;
        pp_st_u32(rec + 0x74, CI(0x800A1E94u, "i", "func_800A1E94", 1, A((u32)e)));
        tpm_unlock();
        u32 c = pp_ld_u32(fp + 0x118);
        pp_st_u8(0x8011EAE8u, (u8)c);
        u32 msg = pp_ld_u32(rec + 0x74) == 3 ? 0 : 0x8008A6A4u;
        u32 cb = pp_ld_u32(0x80144008u);
        CI(cb, "iiiiiii", "pak_error_callback", 7, A(c), A(pp_ld_u32(rec + 0x74)), A(pages), A(0), A(fp + 0xFB), A(fp + 0xFA), A(msg));
        pp_st_u8(0x8011EAE8u, 0xFF);
        if (pp_ld_u32(rec + 0x74) != 3 && pp_ld_s8(rec + 1) == 0) return 0;
        tpm_lock(fp + 0xC4);
        if (pp_ld_u32(rec + 0x74) == 8 && pp_ld_s8(fp + 0xFB) != 0) {
            const u32 s1 = 0x80144030u + pp_ld_u32(fp + 0x118) * 0x304u;
            s32 k = 0;
            int found = 0;
            do {
                pp_st_u32(fp + 0x110, (u32)k);
                u32 v1 = s1 + (u32)k * 0x28u;
                u32 s0 = v1 + 0x8C;
                if ((s32)CI(0x8008AD04u, "ii", "strcmp", 2, A(v1 + 0x9A), A(nm)) == 0 &&
                    (s32)CI(0x8008AD04u, "ii", "strcmp", 2, A(s0 + 0xA), A(ex)) == 0 &&
                    game == pp_ld_u32(s0 + 4) && s5 == pp_ld_u16(s0 + 8)) {
                    found = 1;
                    break;
                }
                k = (s32)pp_ld_u32(fp + 0x110) + 1;
            } while (k < 16);
            if (!found) {
                pp_st_u32(fp + 0x110, (u32)k);
                continue;
            }
            u32 L = 0x80144D60u + (pp_ld_u32(fp + 0x118) << 4);
            tpm_unlock();
            u32 s0 = pp_ld_u32(L + 8);
            while (s0 != 0) {
                u32 v0 = pp_ld_u32(s0);
                if (pp_ld_u32(fp + 0x110) == pp_ld_u8(v0 + 0x11)) {
                    CV(0x800A2680u, "i", "AdjustSpeed", 1, A(s0));
                    break;
                }
                s0 = pp_ld_u32(v0);
            }
            tpm_lock(fp + 0xAC);
        }
        s8 rt = pp_ld_s8(fp + 0xFB);
        if (pp_ld_u32(rec + 0x74) == 6 && rt != 0) rt = 0;
        pp_st_u8(fp + 0xFB, (u8)rt);
        if (rt != 0) continue;
        tpm_unlock();
        return 0;
    }
    const u32 s1 = 0x80144030u + pp_ld_u32(fp + 0x118) * 0x304u;
    CI(0x8000B240u, "ii", "osPfsFreeBlocks", 2, A(pp_ld_u32(fp + 0x68)), A(rec + 0x78));
    for (;;) {
        u32 n = pp_ld_u32(fp + 0x110);
        s32 e = (s32)CI(0x8000A520u, "iii", "osPfsFileState", 3, A(pp_ld_u32(fp + 0x68)), A(n), A(rec + n * 0x28u + 0x8C));
        if (e == 0 && pp_ld_u32(s1 + pp_ld_u32(fp + 0x110) * 0x28u + 0x8C) != 0) break;
        u32 pages = pp_ld_u32(fp + 0x60) >> 8;
        pp_st_u32(rec + 0x74, CI(0x800A1E94u, "i", "func_800A1E94", 1, A((u32)e)));
        pp_st_u32(fp + 0x64, 0x8008A6A4u);
        tpm_unlock();
        u32 c = pp_ld_u32(fp + 0x118);
        u32 cb = pp_ld_u32(0x80144008u);
        pp_st_u8(0x8011EAE8u, (u8)c);
        CI(cb, "iiiiiii", "pak_error_callback", 7, A(c), A(pp_ld_u32(rec + 0x74)), A(pages), A(0), A(fp + 0xFB), A(fp + 0xFA),
           A(pp_ld_u32(fp + 0x64)));
        pp_st_u8(0x8011EAE8u, 0xFF);
        if (pp_ld_s8(rec + 1) == 0) {
            pp_st_u32(s1 + pp_ld_u32(fp + 0x110) * 0x28u + 0x8C, 0);
            return 0;
        }
        tpm_lock(fp + 0x8C);
        if (pp_ld_s8(fp + 0xFB) != 0) continue;
        tpm_unlock();
        pp_st_u32(s1 + pp_ld_u32(fp + 0x110) * 0x28u + 0x8C, 0);
        return 0;
    }
    const u32 s3 = pp_ld_u32(0x801460E0u + 8);
    CV(0x8009211Cu, "ii", "func_8009211C", 2, A(0x801460E0u), A(s3));
    const u32 o = pp_ld_u32(s3);
    pp_st_u32(o + 8, 0);
    pp_st_u32(o + 0xC, 0);
    pp_st_u8(o + 0x10, (u8)pp_ld_u32(fp + 0x118));
    pp_st_u8(o + 0x11, (u8)pp_ld_u32(fp + 0x110));
    u32 sz = pp_ld_u32(s1 + pp_ld_u32(fp + 0x110) * 0x28u + 0x8C);
    pp_st_u32(o + 0x44, (sz + 0xFFu) >> 8);
    pp_st_u32(o + 0x40, sz);
    u32 slot = s1 + pp_ld_u32(fp + 0x110) * 0x28u;
    pp_st_u16(slot + 0x88, (u16)((((sz + 0x1Fu) >> 5) + 7u) >> 3));
    u32 img = CI(0x800974ECu, "ii", "audio_task_complete", 2, A(0), A(pp_ld_u16(slot + 0x88) + pp_ld_u32(o + 0x40)));
    pp_st_u32(o + 0x48, img);
    CV(0x80002790u, "iii", "memset", 3, A(pp_ld_u32(img)), A(0), A(pp_ld_u32(o + 0x40)));
    u32 b = pp_ld_u32(o + 0x48), sz2 = pp_ld_u32(o + 0x40);
    slot = s1 + pp_ld_u32(fp + 0x110) * 0x28u;
    CV(0x80002790u, "iii", "memset", 3, A(pp_ld_u32(b) + sz2), A(0xFF), A(pp_ld_u16(slot + 0x88)));
    slot = s1 + pp_ld_u32(fp + 0x110) * 0x28u;
    pp_st_u8(slot + 0x84, 0);
    pp_st_u8(slot + 0x85, 0);
    pp_st_u8(slot + 0x86, 0);
    CV(0x800A1644u, "iii", "func_800A1644", 3, A(o + 0x12), A(slot + 0x9A), A(0x10));
    CV(0x800A1644u, "iii", "func_800A1644", 3, A(o + 0x35), A(s1 + pp_ld_u32(fp + 0x110) * 0x28u + 0x96), A(4));
    CV(0x800A2D0Cu, "ii", "no_catchup", 2, A(0), A(s3));
    tpm_unlock();
    return s3;
}

/* ---- 0x800C7818 draw_speedometer = the settings note check / repair (cleanup lane C4, docs/125) ----------------
 * ("draw_speedometer" is a historical name: the code draws nothing.) Implicit interface (IPA, callers 0x800C7FB8 /
 * 0x800C7FE4 / 0x800CCF8C / 0x800CCFA0): h = the note handle in fp, repair = the caller's outgoing word sp+4 (this
 * frame's sp+0x24); frame 0x20, s0..s7 are used without saving them (no caller reads them). Note object o = *h, its
 * image s7 = **(o + 0x2C), its pak handle *(o + 8). Returns 1 when a block of the image is found bad, else 0:
 *  - version byte s7+0xC != 0x10: repair -> delete the note (0x800A2680 (*(o + 8))) and return 0; else bad;
 *  - each block's stored checksum against 0x800B466C (data, length); a bad block, with repair: header (+0 over +4,
 *    0x18) re-summed and written (0x800A2504 (pak handle, block, length)); +0x1C (+0x20, 0x15) the 21 option bytes
 *    reset to the defaults 0x80146108 through the setter 0x800B4818 (h, i, value) (it writes them itself); +0x38 (+0x3C,
 *    0xB) 0x800C77C4 (o + 0x21) fills the default 10 bytes, o+0x2B = 1, bcopy 0x80007C68 (+0x3C, o + 0x21, 0xB), re-summed,
 *    written (0xF); +0x48 / +0x5C / +0x6C / +0x80 (+4, 0x10 / 0xC / 0x10 / 8): the setter for options 0x15..0x28 from
 *    0x8014611D with the byte 0x8014978C = 0 / 6 / 0xE / 0x12 around it (restored after), the block cleared (0x80002790)
 *    and written (0x14 / 0x10 / 0x14 / 0xC); then the record tables +0x8C (6 x 0x60), +0x50C (4 x 0x40), +0x60C
 *    (8 x 0xC), +0x66C (1 x 0x18), +0x684 (4 x 0x1C), +0x6F4 (1 x 0x4C): each entry's word 0 against the sum of the
 *    entry's next (size - 4) bytes, a bad entry cleared and written; +0x740 (13 x 0x10, sums of 0xC): a bad entry is
 *    rebuilt by 0x800C760C (implicit s1 = h, s2 = the entry index) and written (0x10). */
static void dsp_write(u32 h, u32 blk, u32 n)
{
    CV(0x800A2504u, "iii", "slot_state_lookup", 3, A(pp_ld_u32(pp_ld_u32(h) + 8)), A(blk), A(n));
}

static void dsp_reset_opts(u32 h, u32 k, u32 blk, u32 n)
{
    s8 s3 = pp_ld_s8(0x8014978Cu);
    pp_st_u8(0x8014978Cu, (u8)k);
    u32 s1 = 0x8014611Du;
    for (u32 i = 0x15; i != 0x29; i++, s1++)
        CV(0x800B4818u, "iii", "audio_bus_mix", 3, A(h), A(i & 0xFF), A((u32)(s32)pp_ld_s8(s1)));
    pp_st_u8(0x8014978Cu, (u8)s3);
    CV(0x80002790u, "iii", "memset", 3, A(blk), A(0), A(n));
    dsp_write(h, blk, n);
}

static u32 dsp_sum(u32 p, u32 n)
{
    return CI(0x800B466Cu, "ii", "format_string_parse", 2, A(p), A(n));
}

static u32 dsp_table(u32 h, u32 rep, u32 s7, u32 off, u32 stride, u32 lim)
{
    u32 bad = 0;
    for (u32 i = 0; i < lim; i += stride) {
        u32 e = s7 + off + i;
        u32 v = dsp_sum(e + 4, stride - 4);
        if (v != pp_ld_u32(e)) {
            bad = 1;
            if (rep != 0) {
                CV(0x80002790u, "iii", "memset", 3, A(e), A(0), A(stride));
                dsp_write(h, e, stride);
            }
        }
    }
    return bad;
}

u32 draw_speedometer_port(u32 h, u32 rep)
{
    PP_FRAME_ROM(sp, 0x20);
    u32 res = 0;
    u32 o = pp_ld_u32(h);
    u32 s7 = pp_ld_u32(pp_ld_u32(o + 0x2C));
    if (pp_ld_u8(s7 + 0xC) != 0x10) {
        if (rep != 0) {
            CV(0x800A2680u, "i", "AdjustSpeed", 1, A(pp_ld_u32(o + 8)));
            return 0;
        }
        res = 1;
    }
    u32 v = dsp_sum(s7 + 4, 0x18);
    if (v != pp_ld_u32(s7)) {
        res = 1;
        if (rep != 0) {
            pp_st_u32(s7, dsp_sum(s7 + 4, 0x18));
            dsp_write(h, s7, 4);
        }
    }
    v = dsp_sum(s7 + 0x20, 0x15);
    if (v != pp_ld_u32(s7 + 0x1C)) {
        res = 1;
        if (rep != 0) {
            for (u32 i = 0; i != 0x15; i++)
                CV(0x800B4818u, "iii", "audio_bus_mix", 3, A(h), A(i & 0xFF), A((u32)(s32)pp_ld_s8(0x80146108u + i)));
        }
    }
    v = dsp_sum(s7 + 0x3C, 0xB);
    if (v != pp_ld_u32(s7 + 0x38)) {
        res = 1;
        if (rep != 0) {
            CV(0x800C77C4u, "i", "func_800C77C4", 1, A(pp_ld_u32(h) + 0x21));
            pp_st_u8(pp_ld_u32(h) + 0x2B, 1);
            CV(0x80007C68u, "iii", "bcopy", 3, A(s7 + 0x3C), A(pp_ld_u32(h) + 0x21), A(0xB));
            pp_st_u32(s7 + 0x38, dsp_sum(s7 + 0x3C, 0xB));
            dsp_write(h, s7 + 0x38, 0xF);
        }
    }
    static const u32 OPT[4][4] = { { 0x48, 0x10, 0, 0x14 }, { 0x5C, 0xC, 6, 0x10 }, { 0x6C, 0x10, 0xE, 0x14 }, { 0x80, 8, 0x12, 0xC } };
    for (int b = 0; b < 4; b++) {
        u32 blk = s7 + OPT[b][0];
        v = dsp_sum(blk + 4, OPT[b][1]);
        if (v != pp_ld_u32(blk)) {
            res = 1;
            if (rep != 0) dsp_reset_opts(h, OPT[b][2], blk, OPT[b][3]);
        }
    }
    res |= dsp_table(h, rep, s7, 0x8C, 0x60, 0x240);
    res |= dsp_table(h, rep, s7, 0x50C, 0x40, 0x100);
    res |= dsp_table(h, rep, s7, 0x60C, 0xC, 0x60);
    res |= dsp_table(h, rep, s7, 0x66C, 0x18, 0x18);
    res |= dsp_table(h, rep, s7, 0x684, 0x1C, 0x70);
    res |= dsp_table(h, rep, s7, 0x6F4, 0x4C, 0x4C);
    for (u32 i = 0; i != 0xD; i++) {
        u32 e = s7 + 0x740 + (i << 4);
        v = dsp_sum(e + 4, 0xC);
        if (v != pp_ld_u32(e)) {
            res = 1;
            if (rep != 0) {
                CV(0x800C760Cu, "ii", "draw_number", 2, A(h), A(i));
                dsp_write(h, e, 0x10);
            }
        }
    }
    (void)sp;
    return res;
}

/* ---- dispatch entries ---------------------------------------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_pak(const PPArg *a) { RET0; (void)a; fe_pak_screen(); return r; }
static PPRet t_page(const PPArg *a) { RET0; fe_pak_set_page(a[0].v.i); return r; }
static PPRet t_find(const PPArg *a) { RET0; r.i = fe_pak_note_find(a[0].v.i); return r; }
static PPRet t_list(const PPArg *a) { RET0; (void)a; fe_pak_list_input(); return r; }
static PPRet t_ctrl(const PPArg *a) { RET0; (void)a; fe_pak_ctrl_input(); return r; }
static PPRet t_draw(const PPArg *a) { RET0; r.i = (u32)fe_pak_draw(a[0].v.i); return r; }
static PPRet t_notes(const PPArg *a) { RET0; (void)a; fe_pak_draw_notes(); return r; }
static PPRet t_ctrls(const PPArg *a) { RET0; (void)a; fe_pak_draw_ctrls(); return r; }
static PPRet t_ghost(const PPArg *a) { RET0; (void)a; ghost_race_setup_port(); return r; }
static PPRet t_maxp(const PPArg *a) { RET0; r.i = (u32)maxpath_zero_controls(a[0].v.i, a[1].v.i); return r; }
static PPRet t_mines(const PPArg *a) { RET0; mines_object_hit(a[0].v.i); return r; }
static PPRet t_disp(const PPArg *a) { RET0; (void)a; apply_display_mode_port(); return r; }
static PPRet t_dnext(const PPArg *a) { RET0; r.i = (u32)pak_dirty_next_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); return r; }
static PPRet t_tdd(const PPArg *a) { RET0; r.i = (u32)track_data_decompress_port(a[0].v.i, a[1].v.i); return r; }
static PPRet t_saves(const PPArg *a) { RET0; save_settings_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i); return r; }
static PPRet t_gnc(const PPArg *a) { RET0; r.i = ghost_note_create_port(a[0].v.i, a[1].v.i); return r; }
static PPRet t_gsave(const PPArg *a) { RET0; r.i = ghost_record_save_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); return r; }
static PPRet t_dmark(const PPArg *a) { RET0; pak_dirty_mark_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); return r; }
static PPRet t_boxcb(const PPArg *a) { RET0; r.i = (u32)fe_pak_box_cb((s32)a[0].v.i); return r; }
static PPRet t_del(const PPArg *a) { RET0; (void)a; fe_pak_draw_delete(); return r; }
static PPRet t_dsp(const PPArg *a) { RET0; r.i = draw_speedometer_port(a[0].v.i, a[1].v.i); return r; }
static PPRet t_tpm(const PPArg *a) { RET0; r.i = track_process_main_port(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i); return r; }
static const PPPortInfo e_pak   = { "fe_pak_screen",       0x803990D0u, "",   'v', 32, t_pak,   'A' };
static const PPPortInfo e_page  = { "fe_pak_set_page",     0x80398B40u, "i",  'v', 32, t_page,  'A' };
static const PPPortInfo e_find  = { "fe_pak_note_find",    0x80398BF0u, "i",  'i', 32, t_find,  'A' };
static const PPPortInfo e_list  = { "fe_pak_list_input",   0x80398C3Cu, "",   'v', 32, t_list,  'A' };
static const PPPortInfo e_ctrl  = { "fe_pak_ctrl_input",   0x80398E70u, "",   'v', 32, t_ctrl,  'A' };
static const PPPortInfo e_draw  = { "fe_pak_draw",         0x803A7918u, "i",  'i', 32, t_draw,  'A' };
static const PPPortInfo e_notes = { "fe_pak_draw_notes",   0x803A7180u, "",   'v', 32, t_notes, 'A' };
static const PPPortInfo e_ctrls = { "fe_pak_draw_ctrls",   0x803A7620u, "",   'v', 32, t_ctrls, 'A' };
static const PPPortInfo e_ghost = { "ghost_race_setup",    0x800D510Cu, "",   'v', 32, t_ghost, 'h' };
static const PPPortInfo e_maxp  = { "MaxPathZeroControls", 0x800A2378u, "ii", 'i', 32, t_maxp,  'h' };
static const PPPortInfo e_mines = { "mines_object_hit",    0x8010DCFCu, "i",  'v', 32, t_mines, 'h' };
static const PPPortInfo e_disp  = { "apply_display_mode",  0x80001E58u, "",   'v', 32, t_disp,  'h' };
static const PPPortInfo e_boxcb = { "fe_pak_box_cb",       0x8039A24Cu, "i",  'i', 32, t_boxcb, 'A' };
static const PPPortInfo e_del   = { "fe_pak_draw_delete",  0x803A6F2Cu, "",   'v', 32, t_del,   'A' };
static const PPPortInfo e_dnext = { "func_800A1C6C",       0x800A1C6Cu, "iiii", 'i', 32, t_dnext, 'h' };
static const PPPortInfo e_tdd   = { "track_data_decompress", 0x800A1F18u, "ii", 'i', 32, t_tdd, 'h' };
static const PPPortInfo e_saves = { "save_settings",       0x800DE20Cu, "iiiiiii", 'v', 32, t_saves, 'h' };
static const PPPortInfo e_gnc   = { "func_800CD104",       0x800CD104u, "ii", 'i', 32, t_gnc, 'h' };
static const PPPortInfo e_gsave = { "func_800CC040",       0x800CC040u, "iiii", 'i', 32, t_gsave, 'h' };
static const PPPortInfo e_dmark = { "func_800A1DD4",       0x800A1DD4u, "iiii", 'v', 32, t_dmark, 'h' };
static const PPPortInfo e_dsp   = { "draw_speedometer",    0x800C7818u, "ii", 'i', 32, t_dsp, 'h' };
static const PPPortInfo e_tpm   = { "track_process_main",  0x800A2D4Cu, "iiiiii", 'i', 32, t_tpm, 'h' };
const PPPortInfo *const fe10_ptpak_entries[] = { &e_pak, &e_page, &e_find, &e_list, &e_ctrl, &e_draw, &e_notes,
                                                 &e_ctrls, &e_ghost, &e_maxp, &e_mines, &e_disp, &e_dnext, &e_dmark, &e_tdd, &e_saves, &e_gnc, &e_gsave, &e_boxcb, &e_del, &e_tpm, &e_dsp, NULL };
/* the oracle-validated subset registered in production (docs/095): 0x800D510C (V3); batch 15 (docs/106 sec. 5):
 * 0x80398B40 fe_pak_set_page, 0x80398BF0 fe_pak_note_find, 0x80001E58 apply_display_mode (V3); batch 15 lane G4
 * (docs/114 sec. 5): 0x800A2378 MaxPathZeroControls, 0x8010DCFC mines_object_hit (V3); batch 15 drafts (docs/104):
 * the pak manager screen and its input / draw functions (V3); final pass lane H (docs/117): 0x800A1C6C / 0x800A1DD4 (V3); final lane F (docs/116): 0x8039A24C fe_pak_box_cb, 0x803A6F2C fe_pak_draw_delete (V3); cleanup lane C4 (docs/125): 0x800A2D4C
 * track_process_main, 0x800C7818 draw_speedometer (V3), and lane H's four validated ports that docs/117 called registered
 * but that were only in fe10_ptpak_entries (production ran a stub there): 0x800A1F18, 0x800DE20C, 0x800CD104, 0x800CC040 */
const PPPortInfo *const fe10_ptpak_validated[] = { &e_ghost, &e_page, &e_find, &e_disp, &e_maxp, &e_mines, &e_pak, &e_list,
                                                   &e_ctrl, &e_draw, &e_notes, &e_ctrls, &e_dnext, &e_dmark, &e_boxcb, &e_del,
                                                   &e_tdd, &e_saves, &e_gnc, &e_gsave, &e_tpm, &e_dsp, NULL };
