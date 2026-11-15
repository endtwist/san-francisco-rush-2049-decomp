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
 * fe10-mutate targets: pak_ghost,pak,pakpage,pakfind,paklist,pakctrl,pakdraw,paknotes,pakctrls,maxpath,mines,dispmode,pakboxcb,pakdel ; funcs: fe_pak_screen,fe_pak_set_page,fe_pak_note_find,fe_pak_list_input,fe_pak_ctrl_input,fe_pak_draw,fe_pak_draw_notes,fe_pak_draw_ctrls,ghost_race_setup_port,maxpath_zero_controls,mines_object_hit,apply_display_mode_port,fe_pak_box_cb,fe_pak_draw_delete,sfx,cprint,spdh_y,list_find,msg_panel */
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
     * hold what the ROM leaves there (0x304 from the multiply, sp+0x4C from osRecvMesg) */
    u32 v = CI(0x800A1F18u, "iii", "track_data_decompress", 3, A(0x304), A(fp + 0x4C), A(a2));
    u32 t0 = pp_ld_u32(fp + 0x58);
    pp_st_u8(0x80144030u + pp_ld_u8(pp_ld_u32(t0) + 0x10) * 0x304u + 8, (u8)v);
    pp_st_u8(0x80144030u + pp_ld_u8(pp_ld_u32(t0) + 0x10) * 0x304u + 7, 0);
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(0x801497D0u), A(0), A(0));
    return pp_ld_s8(0x80144038u + pp_ld_u8(pp_ld_u32(pp_ld_u32(fp + 0x58)) + 0x10) * 0x304u);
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
static PPRet t_boxcb(const PPArg *a) { RET0; r.i = (u32)fe_pak_box_cb((s32)a[0].v.i); return r; }
static PPRet t_del(const PPArg *a) { RET0; (void)a; fe_pak_draw_delete(); return r; }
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
const PPPortInfo *const fe10_ptpak_entries[] = { &e_pak, &e_page, &e_find, &e_list, &e_ctrl, &e_draw, &e_notes,
                                                 &e_ctrls, &e_ghost, &e_maxp, &e_mines, &e_disp, &e_boxcb, &e_del, NULL };
/* the oracle-validated subset registered in production (docs/095): 0x800D510C (V3); batch 15 (docs/106 sec. 5):
 * 0x80398B40 fe_pak_set_page, 0x80398BF0 fe_pak_note_find, 0x80001E58 apply_display_mode (V3); batch 15 lane G4
 * (docs/114 sec. 5): 0x800A2378 MaxPathZeroControls, 0x8010DCFC mines_object_hit (V3); batch 15 drafts (docs/104):
 * the pak manager screen and its input / draw functions (V3); batch 15 final lane F (docs/116): 0x8039A24C fe_pak_box_cb, 0x803A6F2C fe_pak_draw_delete (V3) */
const PPPortInfo *const fe10_ptpak_validated[] = { &e_ghost, &e_page, &e_find, &e_disp, &e_maxp, &e_mines, &e_pak, &e_list,
                                                   &e_ctrl, &e_draw, &e_notes, &e_ctrls, &e_boxcb, &e_del, NULL };
