/*
 * boot_frontend — front-end overlay (image A) functions on the boot path.
 *
 * Image A is the front-end code overlay (ROM pointer at 0x8002B020, loaded at
 * 0x8038A400). The functions here are hand-ported from the ROM in the order the boot
 * reaches them: fe_startup_screen (front-end state 2, the start-up screen), fe_pak_check_screen
 * (state 0x40000000, the title) with its "press start" text callback, fe_after_title
 * (state 4, the screen after the title) with its box callback, fe_menu_row_enabled (is
 * main-menu row `row` enabled, from the s8 table at 0x803B65E4), fe_menu_sequence (a
 * button-sequence matcher) and fe_main_menu (state 0x10, the main menu). They are
 * registered through boot_overlay_add(.., 1), so they run only while image A is resident
 * (the battle overlay shares the addresses). boot_frontend_install registers them.
 *
 * ROM: 0x8039A2A0  fe_startup_screen
 * ROM: 0x803A6A28  fe_startup_text
 * ROM: 0x8038A400  fe_pak_check_screen
 * ROM: 0x803AF744  fe_pak_check_text
 * ROM: 0x8038F454  fe_after_title
 * ROM: 0x803AE51C  fe_after_title_text
 * ROM: 0x8038F744  fe_menu_row_enabled
 * ROM: 0x8038F648  fe_menu_sequence
 * ROM: 0x80390418  fe_main_menu
 */
#include "boot.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

/* 0x8039A2A0 (fe_screen_dispatch, front-end state 2): the start-up screen.
 * First pass: remember whether any of the four pads holds button bit 0 in
 * 0x80156978.. (the per-pad "held" words), install the screen callback
 * 0x800DE20C, start the screen (0x800A377C (1, 0)), mark 0x801497C4 and
 * 0x80149794; if a button was held, skip ahead: 0x800A3508(0x810) -> 0x803BA7EB,
 * request state 0x04000000. Later passes: start the jingle (sound handle
 * 0x803B42CC, started flag 0x803B42D0) and a 3 s deadline; when it has
 * passed (or the screen was left once (0x80149414) and a pad pressed
 * 0x8015694C & 7) stop the jingle and request state 0x40000000 (first time)
 * or 4. */
void fe_startup_screen(void)
{
    PP_FRAME_ROM(fp, 0x20);
    if (pp_ld_s8(0x80149794u) == 0) {
        u32 held = (pp_ld_u32(0x80156978u) & 1) != 0;
        held |= (pp_ld_u32(0x8015697Cu) & 1) != 0;
        held |= (pp_ld_u32(0x80156980u) & 1) != 0;
        held |= (pp_ld_u32(0x80156984u) & 1) != 0;
        pp_st_u8(fp + 0x1F, (u8)held);
        CV(0x800A4508u, "i", "pak_system_init", 1, A(0x800DE20Cu));
        CV(0x800A377Cu, "ii", "pak_poll", 2, A(1), A(0));
        if (pp_ld_s8(0x801497C4u) == 0) pp_st_u8(0x801497C4u, 1);
        s8 h = pp_ld_s8(fp + 0x1F);
        pp_st_u8(0x80149794u, 1);
        if (h != 0) {
            pp_st_u8(0x803BA7EBu, (u8)CI(0x800A3508u, "i", "pak_bytes_to_pages", 1, A(0x810)));
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x04000000u));
            return;
        }
    }
    if (pp_ld_s8(0x803B42D0u) == 0) {
        pp_st_u32(0x803B42CCu, CI(0x800B37E8u, "iiii", "NewMultiBlit", 4, A(0), A(0), A(0x803B4284u), A(2)));
        pp_st_u8(0x803B42D0u, 1);
        CV(0x800014F0u, "f", "viScheduleTick", 1, pp_af(3.0f));
    }
    if (CI(0x800015BCu, "", "viDeadlinePassed", 0) == 0) {
        if (pp_ld_s8(0x80149414u) == 0) return;
        if ((pp_ld_u32(0x8015694Cu) & 7) == 0) return;
    }
    if (pp_ld_u32(0x803B42CCu) != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(pp_ld_u32(0x803B42CCu)));
        pp_st_u32(0x803B42CCu, 0);
    }
    pp_st_u8(0x803B42D0u, 0);
    u32 req = pp_ld_s8(0x80149414u) != 0 ? 4u : 0x40000000u;
    CV(0x800B5570u, "i", "set_next_game_state", 1, A(req));
    pp_st_u8(0x80149414u, 1);
}

/* 0x803A6A28 (an object draw callback, called indirectly by the object draw
 * pass 0x800A04C4): the start-up screen's text layer: begin (0x800B65B4 0.0,
 * 0x800B42F0 0, 0x800B41C0 0, 0x800ED764 2, 0x800B669C (1, 1), 0x800B74A0 1),
 * the box 0x800BE078 (160, 165, 288, 110, -1, 0, string *(0x8017A4E4)+0x3A8),
 * when pad 1 holds exactly 0x3C000 the version line (0x800BE9E8 (210, 30,
 * 0x803B87E8, *(0x8002E440), *(0x8002E444))), when 0x80156994 is set the line
 * at *(0x8017A4E4)+0x398 (0x800B71D4 (160, 10, ..)), then end (0x800B669C
 * (0, 3), 0x800B41C0 1, 0x800ED764 -1, 0x800B65B4 -1.0). Returns 1. */
s32 fe_startup_text(u32 obj)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x28, obj);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    CI(0x800B42F0u, "i", "font_size_set", 1, A(0));
    CI(0x800B41C0u, "i", "text_spacing_set", 1, A(0));
    CV(0x800ED764u, "i", "text_char_spacing_set", 1, A(2));
    CV(0x800B669Cu, "ii", "text_mode_set", 2, A(1), A(1));
    CV(0x800B74A0u, "i", "text_color_set", 1, A(1));
    pp_st_s32(fp + 0x10, -1);
    pp_st_u32(fp + 0x14, 0);
    u32 str = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3A8);
    pp_st_u32(fp + 0x18, str);
    CV(0x800BE078u, "iiiiiii", "text_draw_wrapped", 7, A(0xA0), A(0xA5), A(0x120), A(0x6E), A(0xFFFFFFFFu), A(0), A(str));
    if (pp_ld_u32(0x80156978u) == 0x3C000u) {
        CV(0x800B74A0u, "i", "text_color_set", 1, A(0xE));
        pp_st_u32(fp + 0x10, pp_ld_u32(0x8002E444u));
        CV(0x800BE9E8u, "iiiii", "music_tempo_adjust", 5, A(0xD2), A(0x1E), A(0x803B87E8u), A(pp_ld_u32(0x8002E440u)),
           A(pp_ld_u32(0x8002E444u)));
    }
    if (pp_ld_s8(0x80156994u) != 0) {
        CV(0x800B74A0u, "i", "text_color_set", 1, A(0xE));
        CV(0x800B71D4u, "iii", "text_draw", 3, A(0xA0), A(0xA), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x398)));
    }
    CV(0x800B669Cu, "ii", "text_mode_set", 2, A(0), A(3));
    CI(0x800B41C0u, "i", "text_spacing_set", 1, A(1));
    CV(0x800ED764u, "i", "text_char_spacing_set", 1, A(0xFFFFFFFFu));
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

/* 0x8038A400 (fe_screen_dispatch, front-end state 0x40000000): the title
 * ("press start") screen. Needs a connected pad (records 0x80156CF0, 16 B
 * each, byte 0 = connected); per controller 0..3 that is usable
 * (0x800A1A3C, not 0x800A35F8, not 0x80094FC4) count it (-> 0x803B83A0) and
 * leave at once if 0x800A3518 says so when its 0x800A35BC value has reached
 * 0x800A3508(0x810). With a usable controller (or the first time,
 * 0x80116DB4 == 0) start the title music (handle 0x803B83C8, sound
 * 0x803B83A4) and reset the players (0x800C9158 / 0x800C84C0 (-1, 1));
 * buttons 0x8015694C & 0xC00 toggle 0x803B839C (0x800B5F4C on them); & 3
 * (A / START) -> 0x800B5FC4 and leave. Leaving: stop the music, 0x803BA7EB =
 * 0x800A3508(0x810), request state 0x04000000 (toggle set) or 4. */
void fe_pak_check_screen(void)
{
    PP_FRAME_ROM(fp, 0x28); (void)fp;
    if (pp_ld_u32(0x803B83C8u) == 0) {
        pp_st_u8(0x803B839Cu, 0);
        pp_st_u8(0x80116DB4u, 0);
    }
    if (pp_ld_u32(0x8012E6E0u) != 0) goto leave;
    {
        u32 v = 0x80156CF0u;
        while (pp_ld_s8(v) == 0) {
            v += 0x10;
            if (!(v < 0x80156D30u)) break;
        }
        if (!(v < 0x80156D30u)) goto leave;
    }
    {
        u32 n = 0;
        for (u32 c = 0; c != 4; c++) {
            if (CI(0x800A1A3Cu, "i", "pak_enabled_get", 1, A(c)) == 0) continue;
            if (CI(0x800A35F8u, "i", "pak_state_byte5_get", 1, A(c)) != 0) continue;
            if (CI(0x80094FC4u, "i", "pak_state_byte6_get", 1, A(c)) != 0) continue;
            n++;
            u32 have = CI(0x800A35BCu, "i", "pak_free_pages", 1, A(c));
            u32 need = CI(0x800A3508u, "i", "pak_bytes_to_pages", 1, A(0x810));
            if (have < need) continue;
            if (CI(0x800A3518u, "i", "pak_free_notes_count", 1, A(c)) != 0) goto leave;
        }
        pp_st_u8(0x803B83A0u, (u8)n);
        u32 cnt = n & 0xFF;
        if ((s32)cnt <= 0 && pp_ld_s8(0x80116DB4u) != 0) goto leave;
        if (pp_ld_u32(0x803B83C8u) == 0) {
            pp_st_u32(0x803B83C8u, CI(0x800B37E8u, "iiii", "NewMultiBlit", 4, A(0), A(0), A(0x803B83A4u), A(1)));
            CV(0x800C9158u, "ii", "player_state_set", 2, A(0xFFFFFFFFu), A(1));
            CV(0x800C84C0u, "ii", "player_mode_set", 2, A(0xFFFFFFFFu), A(1));
            cnt = pp_ld_u8(0x803B83A0u);
        }
        u32 b;
        if ((s32)cnt <= 0) {
            b = pp_ld_u32(0x8015694Cu);
            pp_st_u8(0x803B839Cu, 0);
        } else {
            b = pp_ld_u32(0x8015694Cu);
            if (b & 0xC00) {
                CV(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, A(b));
                pp_st_u8(0x803B839Cu, (u8)(pp_ld_s8(0x803B839Cu) == 0));
                b = pp_ld_u32(0x8015694Cu);
            }
        }
        if ((b & 3) == 0) return;
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
    }
leave:
    if (pp_ld_u32(0x803B83C8u) != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(pp_ld_u32(0x803B83C8u)));
        pp_st_u32(0x803B83C8u, 0);
    }
    pp_st_u8(0x803BA7EBu, (u8)CI(0x800A3508u, "i", "pak_bytes_to_pages", 1, A(0x810)));
    CV(0x800B5570u, "i", "set_next_game_state", 1, A(pp_ld_s8(0x803B839Cu) != 0 ? 0x04000000u : 4u));
}

/* 0x803AF744 (object draw callback of the title screen): the "press start"
 * box. Text table T = *(0x8017A4E4). sprintf into a 256-byte frame buffer
 * (format 0x803B92B4; T+0x264 with a usable controller (0x803B83A0 > 0) else
 * T+0x260, T+0x268, T+0x160, T+0x168, 0x800A3508(0x810), T+0x158), drawn by
 * 0x800BE078 (160, 90, 300, 220, -1, 0, buf); then the two option lines
 * T+0x3B0 / T+0x270 (the second only with a usable controller) at y =
 * 200 - 3 * 0x800B3F50(), the selected one (toggle 0x803B839C) in style
 * 0xB / colour 1, the other 0xA / 0x16, offset by one pixel. Returns 1. */
s32 fe_pak_check_text(u32 obj)
{
    PP_FRAME_ROM(fp, 0x140);
    pp_st_u32(fp + 0x140, obj);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    CV(0x800B669Cu, "ii", "text_mode_set", 2, A(1), A(1));
    CI(0x800B42F0u, "i", "font_size_set", 1, A(0xB));
    CV(0x800B74A0u, "i", "text_color_set", 1, A(1));
    u32 a2 = pp_ld_u8(0x803B83A0u) > 0 ? pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x264) : pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x260);
    pp_st_u32(fp + 0x30, a2);
    u32 need = CI(0x800A3508u, "i", "pak_bytes_to_pages", 1, A(0x810));
    u32 T = pp_ld_u32(0x8017A4E4u);
    pp_st_u32(fp + 0x10, pp_ld_u32(T + 0x160));
    pp_st_u32(fp + 0x14, pp_ld_u32(T + 0x168));
    pp_st_u32(fp + 0x18, need);
    pp_st_u32(fp + 0x1C, pp_ld_u32(T + 0x158));
    CI(0x80004990u, "iiiiiiii", "sprintf", 8, A(fp + 0x40), A(0x803B92B4u), A(a2), A(pp_ld_u32(T + 0x268)),
       A(pp_ld_u32(T + 0x160)), A(pp_ld_u32(T + 0x168)), A(need), A(pp_ld_u32(T + 0x158)));
    pp_st_s32(fp + 0x10, -1);
    pp_st_u32(fp + 0x14, 0);
    pp_st_u32(fp + 0x18, fp + 0x40);
    CV(0x800BE078u, "iiiiiii", "text_draw_wrapped", 7, A(0xA0), A(0x5A), A(0x12C), A(0xDC), A(0xFFFFFFFFu), A(0), A(fp + 0x40));
    s32 v = (s32)CI(0x800B3F50u, "", "text_line_height", 0);
    pp_st_s32(fp + 0x38, v);
    pp_st_s32(fp + 0x3C, 200 - v * 3);
    s8 tg = pp_ld_s8(0x803B839Cu);
    CI(0x800B42F0u, "i", "font_size_set", 1, A(tg ? 0xB : 0xA));
    tg = pp_ld_s8(0x803B839Cu);
    CV(0x800B74A0u, "i", "text_color_set", 1, A(tg ? 1 : 0x16));
    tg = pp_ld_s8(0x803B839Cu);
    {
        s32 y = pp_ld_s32(fp + 0x3C) - (tg ? 0 : 1);
        CV(0x800B71D4u, "iii", "text_draw", 3, A(0xA0), A((u32)(s32)(s16)y), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3B0)));
    }
    if (pp_ld_u8(0x803B83A0u) > 0) {
        tg = pp_ld_s8(0x803B839Cu);
        CI(0x800B42F0u, "i", "font_size_set", 1, A(tg ? 0xA : 0xB));
        tg = pp_ld_s8(0x803B839Cu);
        CV(0x800B74A0u, "i", "text_color_set", 1, A(tg ? 0x16 : 1));
        tg = pp_ld_s8(0x803B839Cu);
        s32 y = pp_ld_s32(fp + 0x3C) - (tg ? 1 : 0) + pp_ld_s32(fp + 0x38);
        CV(0x800B71D4u, "iii", "text_draw", 3, A(0xA0), A((u32)(s32)(s16)y), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x270)));
    }
    CV(0x800B669Cu, "ii", "text_mode_set", 2, A(0), A(3));
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

/* 0x8038F454 (fe_screen_dispatch, front-end state 4): the screen after the
 * title. Entered from another state (0x801174BC != 1, != the current state)
 * it requests state 0x10 at once. Otherwise: 0x803B6AEC = -1, 0x80149774
 * counts the visits (up to 2); on first entry the music (0x803B6A78, handle
 * 0x803B6AE8, started 0x803B6AE4) and a 5 s deadline, the two flags
 * 0x801461F8 / 0x80157244 cleared together, 0x800B6138. Button bit 0 of
 * 0x8015694C: stop the music, 0x80092360 (0x4F, 0, 1, 0), 0x8014A119 = 0,
 * byte +1 of the three 0x4C-byte records from 0x8014A164 = 5, state 0x10.
 * Deadline passed: stop the music, state 8 (attract). */
void fe_after_title(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    u32 v0 = pp_ld_u32(0x801174BCu);
    if (v0 != 1) {
        if (pp_ld_u32(0x801174B4u) != v0) {
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x10));
            return;
        }
        pp_st_u32(0x801174BCu, 1);
    }
    if (pp_ld_s32(0x803B6AECu) != -1) pp_st_s32(0x803B6AECu, -1);
    {
        s8 c = pp_ld_s8(0x80149774u);
        if (c < 2) {
            pp_st_s32(0x803B6AECu, -1);
            pp_st_u8(0x80149774u, (u8)(c + 1));
        }
    }
    if (pp_ld_u32(0x803B6AE4u) == 0) {
        pp_st_u32(0x803B6AE8u, CI(0x800B37E8u, "iiii", "NewMultiBlit", 4, A(0), A(0), A(0x803B6A78u), A(3)));
        CV(0x800014F0u, "f", "viScheduleTick", 1, pp_af(5.0f));
        pp_st_u32(0x803B6AE4u, 1);
        if (pp_ld_s8(0x801461F8u) != 0 && pp_ld_s8(0x80157244u) != 0) {
            pp_st_u8(0x801461F8u, 0);
            pp_st_u8(0x80157244u, 0);
        }
        CV(0x800B6138u, "", "controller_and_player_input_clear", 0);
    }
    if (pp_ld_u32(0x8015694Cu) & 1) {
        if (pp_ld_s32(0x803B6AECu) != -1) pp_st_s32(0x803B6AECu, -1);
        if (pp_ld_u32(0x803B6AE8u) != 0) {
            CV(0x800B358Cu, "i", "RemoveBlit", 1, A(pp_ld_u32(0x803B6AE8u)));
            pp_st_u32(0x803B6AE8u, 0);
        }
        pp_st_u32(0x803B6AE4u, 0);
        CI(0x80092360u, "iiii", "snd_play", 4, A(0x4F), A(0), A(1), A(0));
        pp_st_u8(0x8014A119u, 0);
        for (u32 v = 0x8014A164u; v != 0x8014A248u;) {
            v += 0x4C;
            pp_st_u8(v - 0x4B, 5);
        }
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x10));
        return;
    }
    if (CI(0x800015BCu, "", "viDeadlinePassed", 0) == 0) return;
    if (pp_ld_u32(0x803B6AE8u) != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(pp_ld_u32(0x803B6AE8u)));
        pp_st_u32(0x803B6AE8u, 0);
    }
    pp_st_u32(0x803B6AE4u, 0);
    CV(0x800B5570u, "i", "set_next_game_state", 1, A(8));
}

/* 0x803AE51C (object draw callback of state 4): one box. 0x801613E8 == 1:
 * style 0xD, colour 0x16, box 0x800BE078 (160, 190, 320, 110, -1, 0,
 * 0x803B8D64); else style 0xB / 0x16, box (160, 185, 320, 110, -1, 0,
 * T+0x80) and the line T+0x3AC at (160, 205) in colour 0 / style 0xC
 * (T = *(0x8017A4E4)). Returns 1. */
s32 fe_after_title_text(u32 obj)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x28, obj);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    CV(0x800B669Cu, "ii", "text_mode_set", 2, A(1), A(1));
    if (pp_ld_s8(0x801613E8u) == 1) {
        CI(0x800B42F0u, "i", "font_size_set", 1, A(0xD));
        CV(0x800B74A0u, "i", "text_color_set", 1, A(0x16));
        pp_st_s32(fp + 0x10, -1); pp_st_u32(fp + 0x18, 0x803B8D64u); pp_st_u32(fp + 0x14, 0);
        CV(0x800BE078u, "iiiiiii", "text_draw_wrapped", 7, A(0xA0), A(0xBE), A(0x140), A(0x6E), A(0xFFFFFFFFu), A(0), A(0x803B8D64u));
    } else {
        CI(0x800B42F0u, "i", "font_size_set", 1, A(0xB));
        CV(0x800B74A0u, "i", "text_color_set", 1, A(0x16));
        u32 str = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x80);
        pp_st_s32(fp + 0x10, -1); pp_st_u32(fp + 0x14, 0); pp_st_u32(fp + 0x18, str);
        CV(0x800BE078u, "iiiiiii", "text_draw_wrapped", 7, A(0xA0), A(0xB9), A(0x140), A(0x6E), A(0xFFFFFFFFu), A(0), A(str));
        CV(0x800B74A0u, "i", "text_color_set", 1, A(0));
        CI(0x800B42F0u, "i", "font_size_set", 1, A(0xC));
        CV(0x800B71D4u, "iii", "text_draw", 3, A(0xA0), A(0xCD), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3AC)));
    }
    CV(0x800B669Cu, "ii", "text_mode_set", 2, A(0), A(3));
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

/* 0x8038F744 (row): is main-menu row `row` enabled? 0x803B65E4[row] (s8);
 * row 7 also needs 0x80156944 & 0x100 (held); row 6 is 0x801164A1. */
s32 fe_menu_row_enabled(s32 row)
{
    u32 p = (u32)row + 0x803B65E4u;
    s8 v = pp_ld_s8(p);
    if (row == 7 && !(pp_ld_u32(0x80156944u) & 0x100)) v = 0;
    if (p == 0x803B65EAu) v = pp_ld_s8(0x801164A1u);
    return v;
}

/* 0x8038F648: a button-sequence matcher (sequence table *(0x803B4278): count
 * byte at +0, per step "must press" +0x54 / "must hold" +4 words; position
 * 0x803B4280, 1 s window 0x803B427C against the elapsed time 0x8002EB90).
 * 1 when the last step was entered. */
s32 fe_menu_sequence(void)
{
    u32 tab = pp_ld_u32(0x803B4278u);
    if (tab == 0) return 0;
    u32 pos = pp_ld_u32(0x803B4280u);
    if (pos != 0 && pp_ld_f32(0x803B427Cu) <= pp_ld_f32(0x8002EB90u)) {
        pp_st_u32(0x803B4280u, 0);
        pos = 0;
    }
    u32 e = tab + pos * 4;
    u32 press = pp_ld_u32(e + 0x54), hold = pp_ld_u32(e + 4);
    u32 pressed = pp_ld_u32(0x8015694Cu), other = ~(press | hold);
    if (other & pressed) { pp_st_u32(0x803B4280u, 0); return 0; }
    u32 held = pp_ld_u32(0x80156944u);
    if ((held & hold) != hold) return 0;
    if ((pressed & press) != press) return 0;
    if (other & held) return 0;
    pp_st_f32(0x803B427Cu, pp_ld_f32(0x8002EB90u) + 1.0f);
    pp_st_u32(0x803B4280u, pos + 1);
    if (pos + 1 != pp_ld_u8(tab)) return 0;
    return 1;
}

static void menu_sounds_off(void)
{
    if (pp_ld_u32(0x803B65E0u) != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(pp_ld_u32(0x803B65E0u)));
        pp_st_u32(0x803B65E0u, 0);
    }
    CV(0x800B557Cu, "", "view_frame_quads_free", 0);
    for (u32 v = 0x803B6610u; v != 0x803B6A48u; v += 0x3C) {
        s32 h = pp_ld_s32(v + 4);
        if (h != -1) {
            CV(0x80090254u, "i", "scene_node_release_one", 1, A((u32)(s32)(s16)h));
            pp_st_s32(v + 4, -1);
        }
    }
    pp_st_u32(0x803B6A48u, 0);
}

static void menu_next_enabled(u32 dir)
{
    const u32 sel = 0x803B6A68u;
    s32 r;
    do {
        if (dir) {
            r = pp_ld_s32(sel) + 1;
            pp_st_s32(sel, r);
            if (!(r < 10)) { pp_st_s32(sel, 0); r = 0; }
        } else {
            r = pp_ld_s32(sel) - 1;
            pp_st_s32(sel, r);
            if (r < 0) { pp_st_s32(sel, 9); r = 9; }
        }
    } while (CI(0x8038F744u, "i", "fe_menu_row_enabled", 1, A((u32)r)) == 0);
}

/* 0x80390418 (fe_screen_dispatch, front-end state 0x10): the main menu.
 * Selected row 0x803B6A68 (0..9, disabled rows skipped), connected-player
 * count 0x803B6A6C (leading connected pads) bounds the player count
 * 0x8014A108 (s16; Z / START-row buttons 0x1000 / 0x2000 step it while row
 * 0 is selected), A/B/C-up (pressed bits 1, 2, 4) confirm (0x803B6A70 = 1 /
 * 1 / 2), D-pad 0x400 / 0x800 move. Confirm 1 -> the row's state request
 * (jump table 0x803B9404: 0x20, 0x2000, 0x200, 0x800, 0x1000, -, 0x08000000,
 * 0x10000000, -, row 9 = the object set-up 0x800C87F4 / 0x800C878C /
 * 0x800EE7AC), confirm 2 -> state 4; 0x80157244 set -> state 4. Entered
 * from another state: (non-race states with 0x80146116 < 13) the speed
 * set-up 0x800C92DC (0x80146114 / 10, 0x803B9400), 0x800C9194 (6, 1), then
 * state 0x20. */
void fe_main_menu(void)
{
    PP_FRAME_ROM(fp, 0xA0);
    if (pp_ld_s8(0x80157244u) == 0) pp_st_u8(0x801461F8u, 1);
    u32 v0 = pp_ld_u32(0x801174BCu);
    if (v0 != 1) {
        if (pp_ld_u32(0x801174B4u) != v0) {
            if ((v0 & 0x007C0000u) == 0 && pp_ld_s8(0x80146108u + 0xE) < 0xD) {
                f32 a = (f32)pp_ld_s8(0x80146108u + 0xC) / 10.0f;
                CV(0x800C92DCu, "ff", "speed_mode0_wrapper", 2, pp_af(a), pp_af(pp_ld_f32(0x803B9400u)));
                CV(0x800C9194u, "ii", "sync_entry_register", 2, A(6), A(1));
            }
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x20));
            return;
        }
        pp_st_u32(0x801174BCu, 1);
    }
    if (pp_ld_s8(0x803B65DCu) == 0) CV(0x8038FFD8u, "", "fe_menu_enter", 0);
    const u32 sel = 0x803B6A68u, npl = 0x803B6A6Cu, cnt = 0x8014A108u;
    if (CI(0x8038F744u, "i", "fe_menu_row_enabled", 1, A(pp_ld_u32(sel))) == 0) menu_next_enabled(1);
    pp_st_u32(npl, 0);
    for (u32 v = 0x80156CF0u; v != 0x80156D30u; v += 0x10) {
        if (pp_ld_s8(v) != 1) break;
        pp_st_u32(npl, pp_ld_u32(npl) + 1);
    }
    {
        s32 n = pp_ld_s32(npl);
        if (n < pp_ld_s16(cnt)) pp_st_u16(cnt, (u16)(n > 0 ? n : 1));
    }
    u32 b = pp_ld_u32(0x8015694Cu);
    if (b & 1) {
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
        pp_st_u32(sel, 0);
        pp_st_u32(0x803B6A70u, 1);
    } else if (b & 2) {
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
        pp_st_u32(0x803B6A70u, 1);
    } else if (b & 4) {
        CV(0x800B5FC4u, "i", "menu_input_sound_play", 1, A(b));
        pp_st_u32(0x803B6A70u, 2);
    } else if (b & 0x1000) {
        CV(0x800B5F88u, "i", "menu_input_sound_leftright", 1, A(b));
        if (pp_ld_u32(sel) == 0) {
            pp_st_u16(cnt, (u16)(pp_ld_s16(cnt) - 1));
            if (pp_ld_s16(cnt) <= 0) pp_st_u16(cnt, (u16)pp_ld_u32(npl));
        }
    } else if (b & 0x2000) {
        CV(0x800B5F88u, "i", "menu_input_sound_leftright", 1, A(b));
        if (pp_ld_u32(sel) == 0) {
            s32 n = pp_ld_s32(npl);
            pp_st_u16(cnt, (u16)(pp_ld_s16(cnt) + 1));
            if (n < pp_ld_s16(cnt)) pp_st_u16(cnt, 1);
        }
    } else if (b & 0x400) {
        CV(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, A(b));
        menu_next_enabled(0);
    } else if (b & 0x800) {
        CV(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, A(b));
        menu_next_enabled(1);
    }
    CV(0x8038F79Cu, "", "fe_menu_update", 0);
    if (pp_ld_s8(0x80157244u) != 0) {
        menu_sounds_off();
        pp_st_u8(0x803B65DCu, 0);
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(4));
    } else if (pp_ld_u32(0x803B6A70u) != 0) {
        menu_sounds_off();
        u32 c = pp_ld_u32(0x803B6A70u);
        pp_st_u8(0x803B65DCu, 0);
        if (c == 1) {
            u32 row = pp_ld_u32(sel);
            if (row < 10) {
                switch (row) {
                case 0: CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x20)); break;
                case 1: CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x2000)); break;
                case 2: CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x200)); break;
                case 3: CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x800)); break;
                case 4: CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x1000)); break;
                case 6: CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x08000000u)); break;
                case 7: CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x10000000u)); break;
                case 9:
                    CV(0x800C87F4u, "", "snd_cmd_post_music_stop", 0);
                    CV(0x800C878Cu, "", "snd_cmd_post_stop_all", 0);
                    CV(0x800EE7ACu, "", "exit_game_hook", 0);
                    break;
                default: break;   /* rows 5 and 8: no action (table -> 0x803909B8) */
                }
            }
        } else if (c == 2) {
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(4));
        }
        pp_st_u32(0x803B6A70u, 0);
    }
    if (pp_ld_s8(0x801164A1u) == 0) pp_st_u8(0x801164A1u, (u8)CI(0x8038F648u, "", "menu_sequence", 0));
    (void)fp;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_startup(const PPArg *a) { RET0; (void)a; fe_startup_screen(); return r; }

static PPRet t_text(const PPArg *a) { RET0; r.i = (u32)fe_startup_text(a[0].v.i); return r; }
static PPRet t_title(const PPArg *a) { RET0; (void)a; fe_pak_check_screen(); return r; }
static const PPPortInfo fe_803A6A28 = { "fe_startup_text", 0x803A6A28u, "i", 'i', 32, t_text, 'h' };
static const PPPortInfo fe_8038A400 = { "fe_pak_check_screen", 0x8038A400u, "", 'v', 32, t_title, 'h' };
static PPRet t_ttext(const PPArg *a) { RET0; r.i = (u32)fe_pak_check_text(a[0].v.i); return r; }
static const PPPortInfo fe_803AF744 = { "fe_pak_check_text", 0x803AF744u, "i", 'i', 32, t_ttext, 'h' };
static PPRet t_after(const PPArg *a) { RET0; (void)a; fe_after_title(); return r; }
static const PPPortInfo fe_8038F454 = { "fe_after_title", 0x8038F454u, "", 'v', 32, t_after, 'h' };
static PPRet t_attext(const PPArg *a) { RET0; r.i = (u32)fe_after_title_text(a[0].v.i); return r; }
static const PPPortInfo fe_803AE51C = { "fe_after_title_text", 0x803AE51Cu, "i", 'i', 32, t_attext, 'h' };
static PPRet t_row(const PPArg *a) { RET0; r.i = (u32)fe_menu_row_enabled((s32)a[0].v.i); return r; }
static PPRet t_seq(const PPArg *a) { RET0; (void)a; r.i = (u32)fe_menu_sequence(); return r; }
static PPRet t_menu(const PPArg *a) { RET0; (void)a; fe_main_menu(); return r; }
static const PPPortInfo fe_8038F744 = { "fe_menu_row_enabled", 0x8038F744u, "i", 'i', 32, t_row, 'h' };
static const PPPortInfo fe_8038F648 = { "fe_menu_sequence", 0x8038F648u, "", 'i', 32, t_seq, 'h' };
static const PPPortInfo fe_80390418 = { "fe_main_menu", 0x80390418u, "", 'v', 32, t_menu, 'h' };
static const PPPortInfo fe_8039A2A0 = { "fe_startup_screen", 0x8039A2A0u, "", 'v', 32, t_startup, 'h' };

extern const PPPortInfo fe_8038FFD8, fe_8038F79C, fe_803ADDA8, fe_803AE1C0;   /* boot_menu.c */
extern const PPPortInfo fe_8039842C, fe_80397FFC, fe_80394834, fe_80394564, fe_80394B00, fe_80397AD8,
    fe_80396FA0, fe_80395E24, fe_80396F44, fe_80396EE8, fe_803949CC, fe_803968C0, fe_80395E8C;   /* boot_players.c (+ 0x803968C0, 0x80395E8C) */
extern const PPPortInfo fe_80399D10, fe_803998C0, fe_803993EC, fe_80399394;   /* boot_mode.c */
const PPPortInfo *const boot_frontend_entries[] = { &fe_8039842C, &fe_80397FFC, &fe_80394834, &fe_80394564, &fe_80394B00, &fe_80397AD8,
    &fe_80396FA0, &fe_80395E24, &fe_80396F44, &fe_80396EE8, &fe_803949CC, &fe_803968C0, &fe_80395E8C, &fe_80399D10, &fe_803998C0, &fe_803993EC, &fe_80399394, &fe_8038F79C, &fe_8038FFD8, &fe_803ADDA8, &fe_803AE1C0, &fe_8038A400, &fe_8038F454, &fe_8038F648, &fe_8038F744, &fe_80390418, &fe_8039A2A0, &fe_803A6A28, &fe_803AE51C, &fe_803AF744, NULL };

void boot_frontend_install(void)
{
    for (int i = 0; boot_frontend_entries[i]; i++)
        boot_overlay_add_from(boot_frontend_entries[i], 1, "game/boot/boot_frontend.c boot_frontend_entries");
}
