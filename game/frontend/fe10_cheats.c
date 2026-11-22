/*
 * fe10_cheats — the CHEATS screen handler (front-end state 0x08000000).
 *
 * fe_cheats_screen is reached from the main menu with the CHEATS code. On the first frame (cs_init) it mirrors the 21 cheat values (the menu values in
 * cheats, cheat_allcars / alltracks / allparts) from the game's cheat bytes, creates the screen sound and clears the cursor, exit request and code
 * matcher. Each frame: START or A leaves (exit request 2) with a sound; up and down move the cursor over the 21 items (wrapping) and arm that item's
 * code record; left and right change an unlocked item (flip its byte, step through 0..2 or 0..3, or step the fog colour 0..8); a locked item runs the
 * code matcher to unlock it. The abort flag or an exit request closes the screen (next state 4 or 0x10). The draw callback is separate (fe_md_cheats_draw).
 *
 * Native: the cheat bytes are the model's own members (the aliases below name the ones the model still holds under their address), the unlocked
 * bytes cheat_revealed[21], the menu values the members of cheats, the screen sound a `Blit *` (cs_handle), the armed code record a pointer into
 * cheat_codes (cheat_seq). The sound and set_next_game_state callees are called directly; the code matcher is unl_cheat_code_step; the one multi-blit
 * descriptor table the screen is made from is overlay data (its N64 address is passed to NewMultiBlit).
 *
 * ROM: 0x8039C910 (1844 bytes)  fe_cheats_screen
 
 *
 * dc-direct: 0x80092360=audio/snd_play.c, 0x800B358C=hud/RemoveBlit.c, 0x800B37E8=hud/NewMultiBlit.c, 0x800B5570=modes/set_next_game_state.c, 0x800B557C=audio/view_frame_quads_free.c, 0x800B5F88=audio/menu_input_sound_leftright.c, 0x800B8374=objects/view_frame_quads_create.c
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

/* the cheat bytes that the model names by their address */
#define CHEAT_INVISIBLE_CAR unk_80140418     /* menu item 7 */
#define CHEAT_SUPER_TIRES unk_80142DB0       /* item 10: 2 is on */
#define CHEAT_SUICIDE_MODE unk_8017A634      /* item 12: 0..2 */
#define CHEAT_RESURRECT_IN_PLACE unk_801407B0
#define CHEAT_FRAME_SCALE unk_801613AB       /* item 18: 0..3 */
#define CHEAT_TIRE_SCALING unk_801407D0
#define CHEAT_FOG_COLOR old_trans_flag       /* item 20: 0, then 0x13 + the colour 1..8 */

#define CHEAT_COUNT 21
#define PAD_START 4
#define PAD_A 1
#define PAD_LEFT 0x1000
#define PAD_RIGHT 0x2000
#define PAD_UP 0x400
#define PAD_DOWN 0x800
#define FOG_COLOR_BIAS 0x12
#define NEXT_STATE_FRONT_END 4
#define NEXT_STATE_MENU 0x10
#define CHEATS_BLIT_TABLE 0x803B3068u        /* overlay data: the screen's one blit descriptor */

typedef struct MultiBlit MultiBlit;
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const MultiBlit *mblit, s16 nblits);
#undef RemoveBlit
void RemoveBlit(Blit *blit);
void pp_view_frame_quads_create(void);
void pp_view_frame_quads_free(void);
void pp_set_next_game_state(s32 arg0);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_menu_input_sound_leftright(s32 arg0);
s32 unl_cheat_code_step(void);
void fe_cheats_screen(void);

/* the menu value of item k (items 14 to 16 are the cheat_all* words, the rest members of cheats) */
static s16 *cheat_value(s32 k)
{
    switch (nat_index(k, CHEAT_COUNT, __LINE__)) {
    case 0: return &cheats.tail_lock_value;
    case 1: return &cheats.cone_mines_value;
    case 2: return &cheats.car_mines_value;
    case 3: return &cheats.track_orientation_value;
    case 4: return &cheats.auto_abort_value;
    case 5: return &cheats.super_speed_value;
    case 6: return &cheats.invincible_value;
    case 7: return &cheats.invisible_car_value;
    case 8: return &cheats.invisible_track_value;
    case 9: return &cheats.brakes_value;
    case 10: return &cheats.super_tires_value;
    case 11: return &cheats.mass_value;
    case 12: return &cheats.suicide_mode_value;
    case 13: return &cheats.battle_paint_shop_value;
    case 14: return &cheat_allcars;
    case 15: return &cheat_alltracks;
    case 16: return &cheat_allparts;
    case 17: return &cheats.resurrect_in_place_value;
    case 18: return &cheats.frame_scale_value;
    case 19: return &cheats.tire_scaling_value;
    default: return &cheats.fog_color_value;
    }
}

/* item byte ^ 1, and the menu value of item k takes the new byte */
static void flip(s8 *item, s32 k)
{
    *item = (s8)(*item ^ 1);
    *cheat_value(k) = *item;
}

/* item byte + d, wrapped: >= n -> 0, < 0 -> n - 1; the result into the menu value of item k */
static void step(s8 *item, s32 d, s32 n, s32 k)
{
    s32 v;

    *item = (s8)(*item + d);
    v = *item;
    if (v >= n) {
        *item = 0;
        v = *item;
    } else if (v < 0) {
        *item = (s8)(n - 1);
        v = *item;
    }
    *cheat_value(k) = (s16)v;
}

/* the exit tail: screen sound, ambient sounds, set up = 0, the next state */
static void cheats_leave(s32 next)
{
    Blit *sound = cs_handle;

    if (sound != NULL) {
        RemoveBlit(sound);
        cs_handle = NULL;
    }
    pp_view_frame_quads_free();
    cs_init = 0;
    pp_set_next_game_state(next);
}

/* the fog colour item: the byte is 0 (off) or 0x12 + the colour 1..8; the menu value is the colour (0 off) */
static void fog_color_step(s32 d)
{
    s32 v = CHEAT_FOG_COLOR;

    if (v < FOG_COLOR_BIAS + 1)
        CHEAT_FOG_COLOR = 0;
    else
        CHEAT_FOG_COLOR = (s8)(v - FOG_COLOR_BIAS);
    CHEAT_FOG_COLOR = (s8)(CHEAT_FOG_COLOR + d);
    v = CHEAT_FOG_COLOR;
    if (v >= 9) {
        CHEAT_FOG_COLOR = 0;
        v = CHEAT_FOG_COLOR;
    } else if (v < 0) {
        CHEAT_FOG_COLOR = 8;
        v = CHEAT_FOG_COLOR;
    }
    cheats.fog_color_value = (s16)v;
    if (v != 0)
        CHEAT_FOG_COLOR = (s8)(v + FOG_COLOR_BIAS);
}

void fe_cheats_screen(void)
{
    u32 pad;
    s32 cur;

    if (cs_init == 0) {
        s32 fog_byte = old_trans_flag;
        s32 fog_value;
        s32 tire_scaling = CHEAT_TIRE_SCALING;

        cheats.tail_lock_value = tail_lock;
        cheats.cone_mines_value = cheats_8013FECC.cone_mines;
        cheats.car_mines_value = cheats_8013FECC.car_mines;
        cheats.auto_abort_value = cheats_8013FECC.auto_abort;
        cheats.super_speed_value = cheats_801427A1.super_speed;
        cheats.invincible_value = human_nocrash;
        cheats.invisible_car_value = CHEAT_INVISIBLE_CAR;
        cheats.invisible_track_value = scenery_off.scenery_disabled;
        cheats.brakes_value = no_brake;
        cheats.super_tires_value = (s16)(CHEAT_SUPER_TIRES == 2);
        cheats.mass_value = cheats_80143F1C.mass;
        cheats.suicide_mode_value = CHEAT_SUICIDE_MODE;
        cheats.resurrect_in_place_value = CHEAT_RESURRECT_IN_PLACE;
        cheats.frame_scale_value = CHEAT_FRAME_SCALE;
        cheats.fog_color_value = (s16)fog_byte;
        cheats.tire_scaling_value = (s16)tire_scaling;
        fog_value = cheats.fog_color_value;
        if (fog_value >= 9)
            cheats.fog_color_value = 0;
        else if (fog_value < 0)
            cheats.fog_color_value = 8;
        pp_view_frame_quads_create();
        cs_handle = pp_NewMultiBlit(0, 0, (const MultiBlit *)nat_ptr(CHEATS_BLIT_TABLE), 1);
        cs_sel = 0;
        cs_exit = 0;
        cheat_seq = &cheat_codes[0];
        code_deadline = 0.0f;
        cheat_step = 0;
        cs_init = 1;
    }
    pad = any_edge;
    if (pad & (PAD_START | PAD_A)) {
        pp_snd_play((pad & PAD_A) ? 0x2Eu : 0x26u, 0, 1, 0);
        pad = any_edge;
        cs_exit = 2;
    } else {
        u32 rep = any_repeat;

        if (rep & (PAD_UP | PAD_DOWN)) {
            if (rep & PAD_UP) {
                pp_snd_play(0x28, 0, 1, 0);
                cur = cs_sel - 1;
                cs_sel = cur;
                if (cur < 0) {
                    cur = CHEAT_COUNT - 1;
                    cs_sel = cur;
                }
            } else {
                pp_snd_play(0x27, 0, 1, 0);
                cur = cs_sel + 1;
                cs_sel = cur;
                if (cur >= CHEAT_COUNT) {
                    cs_sel = 0;
                    cur = 0;
                }
            }
            cheat_seq = &NAT_AT(cheat_codes, cur);
            code_deadline = 0.0f;
            pad = any_edge;
            cheat_step = 0;
        }
    }
    cur = cs_sel;
    if ((pad & (PAD_LEFT | PAD_RIGHT)) && NAT_AT(cheat_revealed, cur) != 0) {
        s32 d = (pad & PAD_LEFT) ? -1 : 1;

        pp_menu_input_sound_leftright((s32)pad);
        cur = cs_sel;
        if ((u32)cur < CHEAT_COUNT) {
            switch (cur) {
            case 0: flip(&tail_lock, 0); break;
            case 1: flip(&cheats_8013FECC.cone_mines, 1); break;
            case 2: flip(&cheats_8013FECC.car_mines, 2); break;
            case 3: cheats.track_orientation_value ^= 1; break;
            case 4: flip(&cheats_8013FECC.auto_abort, 4); break;
            case 5: flip(&cheats_801427A1.super_speed, 5); break;
            case 6: flip(&human_nocrash, 6); break;
            case 7: flip(&CHEAT_INVISIBLE_CAR, 7); break;
            case 8: flip(&scenery_off.scenery_disabled, 8); break;
            case 9: flip(&no_brake, 9); break;
            case 10:
                CHEAT_SUPER_TIRES = (CHEAT_SUPER_TIRES == 0) ? 2 : 0;
                cheats.super_tires_value = (s16)(CHEAT_SUPER_TIRES == 2);
                break;
            case 11: step(&cheats_80143F1C.mass, d, 3, 11); break;
            case 12: step(&CHEAT_SUICIDE_MODE, d, 3, 12); break;
            case 13: cheats.battle_paint_shop_value ^= 1; break;
            case 14: cheat_allcars ^= 1; break;
            case 15: cheat_alltracks ^= 1; break;
            case 16: cheat_allparts ^= 1; break;
            case 17: flip(&CHEAT_RESURRECT_IN_PLACE, 17); break;
            case 18: step(&CHEAT_FRAME_SCALE, d, 4, 18); break;
            case 19: flip(&CHEAT_TIRE_SCALING, 19); break;
            case 20: fog_color_step(d); break;
            }
        }
    }
    if (NAT_AT(cheat_revealed, cur) == 0) {
        s32 matched = unl_cheat_code_step();

        NAT_AT(cheat_revealed, cs_sel) = (s8)matched;
    }
    if (abort_flag != 0)
        cheats_leave(NEXT_STATE_FRONT_END);
    else if (cs_exit != 0)
        cheats_leave(NEXT_STATE_MENU);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_cheats(const PPArg *a) { RET0; (void)a; fe_cheats_screen(); return r; }
static const PPPortInfo ch_8039C910 = { "fe_cheats_screen", 0x8039C910u, "", 'v', 32, t_cheats, 'A' };
const PPPortInfo *const fe10_cheats_entries[] = { &ch_8039C910, NULL };
