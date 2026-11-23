/*
 * AnimateDot — blit callback of a player's dot on the track map.
 *
 * AnimID selects the player slot through 0x80142DB4. Hidden with five or more players, an unused slot or the map option (0x80156BDCu) off. Otherwise
 * it scales the world bounds (0x801407B4 maximum, 0x801407D4 minimum, x and z) into the map texture (size 0x801161C4 minus 8, keeping the aspect
 * ratio), puts the dot at the car's position, and flashes it.
 *
 * ROM: 0x80109A60 (1268 bytes)
 * Native: the blit is a Blit record, the cars are cars[] / game_car[], the map origin is map_origin[players - 1] (spec) and the texture size
 * hud_word_table[5].second; the draw slot of the blit is ui_sprites[render_slot].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "hud/blit_native.h"

#define MAP_MAX_Z (map_z_bounds.map_max_z) /* the z of the world bounds, next to x (map_max / map_min) */
#define MAP_MIN_Z (map_min_z)
#define MAP_TEXTURE_SIZE (hud_word_table[5].second)

static s32 pp_Hidden(Blit *blt, s32 hide);
s32 pp_AnimateDot(Blit *blt);

static s32 pp_Hidden(Blit *blt, s32 hide)
{
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        pp_UpdateBlit(blt);
    }
    return blt->hide;
}

s32 pp_AnimateDot(Blit *blt)
{
    const Car *m;
    const CarData *car;
    s16 flash;
    s16 slot;
    s16 size;
    u32 id;
    s32 world_width;
    s32 world_height;
    s32 map_width;
    s32 map_height;
    s32 xo;
    s32 yo;
    const HudXY *origin;

    id = blt->anim_id;
    slot = results_order_slots[id & 15];
    if (pp_Hidden(blt, nplayers >= 5 || slot == -1 || !gfx_stunt_map_misc.map_on))
        return 1;
    m = &NAT_AT(cars, slot);
    car = &NAT_AT(game_car, slot);
    world_width = map_max - map_min;
    world_height = MAP_MAX_Z - MAP_MIN_Z;
    size = blt->height;
    if (world_height < world_width) {
        map_width = MAP_TEXTURE_SIZE - 8;
        map_height = pp_div_s32((s32)((u32)world_height * (u32)(MAP_TEXTURE_SIZE - 8)), world_width);
    } else {
        map_height = MAP_TEXTURE_SIZE - 8;
        map_width = pp_div_s32((s32)((u32)world_width * (u32)(MAP_TEXTURE_SIZE - 8)), world_height);
    }
    xo = pp_div_s32(MAP_TEXTURE_SIZE - map_width - 8, 2) + 4;
    yo = pp_div_s32(MAP_TEXTURE_SIZE - map_height - 8, 2) + 4;
    origin = &NAT_AT(map_origin, nplayers - 1);
    blt->x = (s16)(origin->x + xo - pp_div_s32(size + MAP_TEXTURE_SIZE, 2));
    blt->y = (s16)(origin->y + yo - pp_div_s32(size + MAP_TEXTURE_SIZE, 2));
    if (mirror_b.mirrored) {
        blt->x = pp_cv_s16((f32)blt->x + ((car->pos[0] - (f32)(s32)map_min) * (f32)map_width) / (f32)world_width);
    } else {
        blt->x = pp_cv_s16((f32)blt->x + ((f32)(map_width - 1) - ((car->pos[0] - (f32)(s32)map_min) * (f32)map_width) / (f32)world_width));
    }
    blt->y = pp_cv_s16((f32)blt->y + ((car->pos[2] - (f32)(s32)MAP_MIN_Z) * (f32)map_height) / (f32)world_height);
    NAT_AT(ui_sprites, blt->render_slot).flags = (u8)(ui_sprites[blt->render_slot].flags | 1);
    flash = (s16)(car->clear || m->enabled || !m->done_b || m->hide_car_7DF_ || m->respawn != -1);
    if (car->pl_excluded > 0)
        flash = 0;
    if (slot < track_state_block.nslots) {
        blt->alpha = (u8)((sched.retrace_count & 8) && flash ? 64 : 255);
        if (m->kind == 2)
            stat_race_update(blt, (s32)slot, (s32)size, (s32)size);
        else if (m->kind == 1)
            stat_race_update(blt, 7, (s32)size, (s32)size);
    } else {
        return pp_Hidden(blt, 1);
    }
    pp_UpdateBlit(blt);
    return 1;
}

PPRet pp_thunk_AnimateDot(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateDot((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_AnimateDot = { "AnimateDot", 0x80109A60u, "i", 'i', 32, pp_thunk_AnimateDot, 'g' };
