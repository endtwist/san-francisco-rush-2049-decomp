/*
 * race_hud_and_hint_update — race HUD start-up and the rotating hint box.
 *
 * The first time through a race (0x80154198 == 0) it clears the four HUD icon
 * slots (three floats and two s16 model ids each) and starts the HUD sounds
 * and loops (variants for the pad configuration, debug_flags bit 3 and 2 or 3
 * players; modes 4 and 6 call the overlay 0x803925D0 instead of cue
 * 0x80114C58). With debug_flags bit 3 and 0x80138660 set, every 0x8015462C
 * seconds it advances to the next hint text, picks a random screen corner
 * (0..3) from the LCG at 0x8011735C, measures the title and lines (up to 11
 * pointers per hint) and opens a text box at that corner. Despite the name
 * it draws no skid marks.
 *
 * ROM: 0x800F0100 (1396 bytes)
 * Native: the four players' icon slots are laptime_timer[i], split_time[i] and split_last[i] (the three floats) and hud_coin_icon[i * 2 + j].handle (the two
 * model ids); the hint lines are arr_80114A0C[hint].strs[line] (string addresses of the ROM, measured by address), the hint title an entry of the menu
 * strings (lang_text.strings with the header halfword 0, nat_be16 / nat_be32). The blit lists handed to NewMultiBlit are ROM data.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "rom_calls.h"

void pp_race_hud_and_hint_update(void);

/* the blit lists of the HUD (ROM data) and the sound cue each start-up variant takes */
#define BLIT_HUD_DEBUG 0x80115A44u
#define BLIT_HUD_TWO_PLAYERS 0x801159FCu
#define BLIT_HUD_THREE_PLAYERS 0x80115A20u
#define BLIT_HUD_STANDARD 0x80114C58u
#define BLIT_HUD_MAIN 0x801158DCu

static u32 width(u32 s) { return (u32)text_width(s, -1); }
static u32 snd(u32 cue, u32 k)
{
    return (u32)NewMultiBlit(0, 0, cue, k);
}
static u32 hint_line(s32 hint, s32 line)
{
    return nat_map_n64(NAT_AT(NAT_AT(arr_80114A0C, hint).strs, line));
}

void pp_race_hud_and_hint_update(void)
{
    int init = 0;
    u32 lock = nat_map_n64(&arr_801461C0[4]);

    if (race_hud.blit_main == 0) {
        s32 i, j;
        u32 fl;

        for (i = 0; i < 4; i++) {
            laptime_timer[i] = 0.0f;
            split_time[i] = 0.0f;
            split_last[i] = 0.0f;
            for (j = 0; j < 2; j++)
                hud_coin_icon[i * 2 + j].handle = -1;
        }
        fl = gstate;
        if ((s32)(fl << 6) < 0 || (fl & 8)) {
            race_hud.blit_main = snd(BLIT_HUD_DEBUG, 1);
        } else {
            if (unk_80156994 != 0 || track_index >= 6) {
                s32 n = nplayers;

                if (n == 2)
                    players_hud_blit = (s32)snd(BLIT_HUD_TWO_PLAYERS, 1);
                else if (n == 3)
                    players_hud_blit = (s32)snd(BLIT_HUD_THREE_PLAYERS, 1);
            }
            if (game_mode == 6 || game_mode == 4)
                pp_call_v(0x803925D0u, "i", "func_803925D0", 1, pp_ai(0));
            else
                race_hud.blit_standard = snd(BLIT_HUD_STANDARD, 0x59);
            race_hud.blit_main = snd(BLIT_HUD_MAIN, 8);
        }
        unk_80142D70 = 0;
        init = 1;
    }
    if (!(gstate & 8))
        return;
    if (unk_80138660 == 0)
        return;
    if (init) {
        f32 t;

        unk_80154394 = -1;
        viScheduleTick(90.0f);
        t = viGetTimeToDeadline();
        unk_8015462C = t / 13.0f;
        unk_80154644 = timer_sec;
    }
    {
        f32 next = unk_80154644;
        f32 per, r, m, q;
        u32 lcg;
        u32 title;
        s32 hint, corner, x, y;
        u32 line;

        if (!(next <= timer_sec))
            return;
        per = unk_8015462C;
        lcg = (u32)seed.unk_0_0 * 0x41C64E6Du + 0x3039u;
        unk_80154394 = unk_80154394 + 1;
        seed.unk_0_0 = (s32)lcg;
        unk_80154644 = next + per;
        r = (f32)(((s32)lcg >> 16) & 0x7FFF);
        m = r * 4.0f;
        q = m / 32768.0f;
        unk_801543A0 = pp_f2i_s32(q);
        rom_osRecvMesg(lock, 0, 1);
        text_font_set(11);
        rom_osSendMesg(lock, 0, 0);
        hint = unk_80154394;
        title = nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0) * 4u + (u32)hint * 4u));
        unk_801543A8 = width(title);
        unk_801543B0 = 0;
        line = hint_line(hint, 0);
        while (line != 0) {
            if (unk_801543A8 < width(line))
                unk_801543A8 = width(hint_line(hint, (s32)unk_801543B0));
            unk_801543B0 = unk_801543B0 + 1;
            line = hint_line(hint, (s32)unk_801543B0);
        }
        corner = unk_801543A0;
        if (corner == 0) {
            x = 0x14;
            y = 0x14;
        } else if (corner == 1) {
            x = 0x118 - (s32)unk_801543A8;
            y = 0x14;
        } else if (corner == 2) {
            x = 0x14;
            y = 0x91 - (s32)unk_801543B0 * 10;
        } else {
            x = 0x118 - (s32)unk_801543A8;
            y = 0x91 - (s32)unk_801543B0 * 10;
        }
        ui_boxes_release_all(0);
        ui_box_create(x, y, (u32)x + unk_801543A8 + 0x14, unk_801543B0 * 10u + (u32)y + 0x20, 0xC0, 0, 0, 0);
    }
}

PPRet pp_thunk_race_hud_and_hint_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_hud_and_hint_update();
    return r;
}
const PPPortInfo pp_info_race_hud_and_hint_update = { "race_hud_and_hint_update", 0x800F0100u, "", 'v', 32, pp_thunk_race_hud_and_hint_update, 'o' };
