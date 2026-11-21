/*
 * AnimateFlag — blit callback that places a map marker for the finish checkpoint.
 *
 * The marker takes the x and z of the finish checkpoint (checkpoints[cp_hdr.finish_checkpoint].pos_0) and converts them into the marker's x, y on the HUD
 * map (the world bounds scaled into the map texture, keeping the aspect ratio, as AnimateDot does for a car). The blit is hidden with five or more
 * players, with two or more laps left, in game modes 4, 5 and 6 and with the map option off. While it is hidden because of the lap count (not in game
 * mode 1, not with gstate bit 8) the lap count is drawn as text at the marker's position, in a shadow and a face colour; otherwise the blit is shown
 * (alpha 128, mirrored in a mirrored race) and its flag animation steps through five frames every 100 ticks.
 *
 * Native: the blit is a Blit record (anim_id the frame, unk_30 the frame timer), the checkpoint a Checkpoint of checkpoints[], the map origin
 * map_origin[players - 1] and the texture size arr_80116198[5].unk_4 as in AnimateDot. The two lap count formats are entries of the pool hud_text, handed to the text
 * printer as typed arguments. The text branch is carried over from the ROM
 * but cannot run: the first test hides the blit and returns whenever laps_left >= 2, which is the only way the second test can hide it without
 * game mode 1 or gstate bit 8 (the seeded and perturbed cases, whose callee logs the unconverted port confirmed, never take it).
 *
 * ROM: 0x80109F54 (1504 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#include "render/rdl_text.h"

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);

#define MAP_MAX_Z (hud_801407B8.map_max_z) /* the z of the world bounds, next to x (map_max / map_min) */
#define MAP_MIN_Z (unk_801407D8)
#define MAP_TEXTURE_SIZE (arr_80116198[5].unk_4)
#define LAP_FMT_SHADOW 0xAC /* offset in hud_text of the format of the shadow pass of the lap count */
#define LAP_FMT_FACE 0xB0   /* offset in hud_text of the format of the face pass */

s32 pp_AnimateFlag(Blit *blt);

/* a hidden flag changes the blit's hide byte once, and the HUD is told */
static void hide_set(Blit *blt, s32 hide)
{
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        UpdateBlit(nat_map_n64(blt));
    }
}

static void font_set_locked(u32 lock, s32 font)
{
    rom_osRecvMesg(lock, 0, 1);
    text_font_set(font);
    rom_osSendMesg(lock, 0, 0);
}

s32 pp_AnimateFlag(Blit *blt)
{
    s32 hide;
    s32 world_w;
    s32 world_h;
    s32 map_w;
    s32 map_h;
    s32 x;
    s32 y;
    s32 half;
    s32 tex;
    s32 centre;
    const Checkpoint *finish;
    const HudXY *origin;

    hide = nplayers >= 5 || laps_left >= 2 || game_mode == 6 || game_mode == 4 || game_mode == 5 || unk_80156B88.unk_54 == 0;
    hide_set(blt, hide);
    if (blt->hide != 0)
        return 1;
    world_w = map_max - map_min;
    world_h = MAP_MAX_Z - MAP_MIN_Z;
    tex = MAP_TEXTURE_SIZE - 8;
    if (world_h < world_w) {
        map_w = tex;
        map_h = pp_div_s32((s32)((u32)world_h * (u32)tex), world_w);
    } else {
        map_h = tex;
        map_w = pp_div_s32((s32)((u32)world_w * (u32)tex), world_h);
    }
    origin = &NAT_AT(map_origin, nplayers - 1);
    centre = pp_div_s32(MAP_TEXTURE_SIZE, 2);
    x = origin->x + (pp_div_s32(MAP_TEXTURE_SIZE - map_w - 8, 2) + 4) - centre;
    y = origin->y + (pp_div_s32(MAP_TEXTURE_SIZE - map_h - 8, 2) + 4) - centre;
    finish = &checkpoints[nat_idx(cp_hdr.finish_checkpoint, 10)];
    if (mirror_b.unk_0_0 != 0)
        x = pp_f2i_s32((f32)x + ((finish->pos_0[0] - (f32)map_min) * (f32)map_w) / (f32)world_w);
    else
        x = pp_f2i_s32((f32)x + ((f32)(map_w - 1) - ((finish->pos_0[0] - (f32)map_min) * (f32)map_w) / (f32)world_w));
    y = pp_f2i_s32((f32)y + ((finish->pos_0[2] - (f32)MAP_MIN_Z) * (f32)map_h) / (f32)world_h);
    half = pp_div_s32(blt->width, 2);
    blt->x = (s16)(x - half);
    blt->y = (s16)(y - half);

    hide = game_mode == 1 || laps_left >= 2 || (gstate & 8) != 0;
    hide_set(blt, hide);
    if (blt->hide != 0) {
        if (game_mode != 1 && !(gstate & 8)) {
            u32 lock = nat_map_n64(&arr_801461C0[4]); /* 0x801461D0 */
            const RdlArg lap_args[] = { { 'i', { .i = laps_left } }, { 0, { .i = 0 } } };

            font_set_locked(lock, nplayers < 4 ? 6 : 7);
            text_depth_set(0.0f);
            justify_v = 1;
            justify = 1;
            text_color_set(0);
            pp_text_printf((s32)(s16)(x + 1), (s32)(s16)(y + 1), &hud_text[LAP_FMT_SHADOW], lap_args);
            text_color_set(11);
            pp_text_printf((s32)(s16)x, (s32)(s16)y, &hud_text[LAP_FMT_FACE], lap_args);
            justify_v = 3;
            justify = 0;
            text_depth_set(-1.0f);
        }
    } else {
        if (mirror_b.unk_0_0 != 0)
            blt->flip = 1;
        blt->alpha = 128;
        if (walk_disable == 0)
            blt->unk_30 = pp_f2i_s32((f32)blt->unk_30 - tick_dt * 1.0e3f);
        if (blt->unk_30 <= 0) {
            blt->unk_30 = 100;
            blt->anim_id = pp_rem_u32(blt->anim_id + 1, 5u);
        }
        stat_race_update(nat_map_n64(blt), blt->anim_id, (s32)blt->width, (s32)blt->width);
    }
    return 1;
}

PPRet pp_thunk_AnimateFlag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_AnimateFlag((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_AnimateFlag = { "AnimateFlag", 0x80109F54u, "i", 'i', 32, pp_thunk_AnimateFlag, 'g' };
