/*
 * battle_hud3 — per-player weapon HUD callback.
 *
 * battle_player_hud is installed by battle_hud_attach in each player's HUD record. Per frame it keeps the player's lock-on markers and weapon icon in step with the
 * weapon the player holds: it releases them when the weapon changes or the car is dead, builds them for the weapon's kind, pulses the icon scale with a random
 * component, places the lock-on markers in each viewport and offsets the icon to the car model's mount point (battle_mount).
 *
 * ROM: 0x8038AA8C (7812 bytes)  battle_player_hud
 *
 * Native: the kind-0 markers (a ring of five and a centre marker) are the player's BattleHud record, the kind-1 markers (five) its BattleLock record, the weapon kind
 * they were built for battle_ovl_hud_marker_state[player]; the car's transform is the transform of its scene node. The offsets and timings the ROM loads from image-B
 * data are the floats written out.
 */
#include "battle.h"

#define ROWS(m) ((f32 (*)[3])(m))

/* marker transform := the car's matrix; position := the car's position + ox * row 0 + oy * row 1 + oz * row 2, accumulated in the ROM's order */
static void place_marker(const Xform *car, Xform *marker, f32 ox, f32 oy, f32 oz)
{
    mat3_copy(car->m, marker->m);
    marker->pos_x = ox * car->m[0] + car->pos_x;
    marker->pos_y = ox * car->m[1] + car->pos_y;
    marker->pos_z = ox * car->m[2] + car->pos_z;
    marker->pos_x = oy * car->m[3] + marker->pos_x;
    marker->pos_y = oy * car->m[4] + marker->pos_y;
    marker->pos_z = oy * car->m[5] + marker->pos_z;
    marker->pos_x = oz * car->m[6] + marker->pos_x;
    marker->pos_y = oz * car->m[7] + marker->pos_y;
    marker->pos_z = oz * car->m[8] + marker->pos_z;
}

/* show a marker node to the viewports and, for a player with a viewport of its own (a split screen), hide it from that one */
static void show_in_view(const CarData *pl, s32 node)
{
    s32 v;

    scene_node_show(node, 0, 0xF);
    v = pl->view_slot;
    if (v >= 0 && pl->render_state < 2)
        scene_node_hide(node, 1, 1u << (v & 31));
}

/* the mount point of the car's model for weapon w */
static const MountVec *mount_of(const Car *car, s32 w)
{
    return &ARRAY_AT(ARRAY_AT(battle_mount, w).pos, car->car_type);
}

/* Per-player weapon HUD callback, installed in the player's HUD record (record.index the player, record.handle the HUD object). alive == 0, or the car dead: the markers
 * are released (state 1: the lock markers, state 0: the ring), weapon 8 / ammo -1, the object hidden. Otherwise: the object's colour = the player's colour (alpha raised
 * to >= 0x30 while armoured) on its car part node, the car's transform from the node; weapon 8 hides the object, else it is shown in the player's viewport.
 * Weapon changed (against the marker state): the old markers are released, the state is the weapon; weapon 0 builds the 5 + 1 ring markers (resources hud_res[0..4] and
 * [6], colour 0x00FF00FF, a 1.5 + rand(1.5) pulse scale), weapon 1 the 5 lock markers (colour 0xFFFF2BFF), weapons 0..7 pick HUD icon 0xD8 + kind and offset the icon to the
 * mount point; weapon 8 returns. Every frame: the markers follow the car (mount + the per-kind offset). State 1: the flash timer (1/30 s); from the player's countdown
 * >= 5 two random markers (rand 4 + 1 and the next, wrapping to 1) are turned and scaled and shown. State 0: the ring animation (step, frame of icon_frame, 1/30 s) and the
 * flash (1/15 s); from the countdown >= 5 a restart with four turned and scaled markers; last, the ring scale. */
void battle_player_hud(CarSlot *rec, s32 alive)
{
    s32 p = rec->index;
    CarData *pl = BATTLE_PLAYER(p);
    Car *car = BATTLE_CAR(p);
    BattleHud *hud = &ARRAY_AT(battle_hud, p);
    BattleLock *lock = &ARRAY_AT(battle_lock, p);
    s8 *state = &ARRAY_AT(battle_ovl_hud_marker_state, p).weapon_kind;
    CarPartSlot *part = &ARRAY_AT(car_part_slots, p);
    u32 marker_color = 0x00FF00FFu;
    u32 color;
    Xform *m;
    s32 w;
    s32 i;
    f32 ox, oy, oz;

    if ((s16)alive == 0 || car->enabled != 0) {
        s32 st = *state;

        if (st == 1)
            battle_lock_release(p);
        else if (st == 0)
            battle_hud_release(p);
        pl->pl_weapon = 8;
        pl->pl_ammo = -1;
        scene_node_hide(rec->handle, 0, 0xF);
        return;
    }
    color = battle_owner_color(pl);
    scene_node_color_set((s16)part->hud_node, &color);
    m = scene_node_matrix_get((s16)part->model_nodes[0]);
    if (pl->pl_weapon == 8) {
        scene_node_hide(rec->handle, 1, 0xF);
    } else if (pl->view_slot >= 0 && pl->render_state < 2) {
        scene_node_show(rec->handle, 0, 0xF);
        scene_node_hide(rec->handle, 1, 1u << (pl->view_slot & 31));
    } else {
        scene_node_show(rec->handle, 0, 0xF);
    }

    w = pl->pl_weapon;
    if (w != *state) {
        s32 st = *state;
        s32 icon;

        if (st == 1)
            battle_lock_release(p);
        else if (st == 0)
            battle_hud_release(p);
        *state = (s8)pl->pl_weapon;
        switch ((u8)pl->pl_weapon) {
        case 0: {
            const MountVec *mount = mount_of(car, w);

            ox = mount->v[0] + 0.16f;
            oy = mount->v[1] + 0.48f;
            oz = mount->v[2] + 2.57f;
            icon = 0xD8;
            for (i = 0; i < 5; i++) {
                place_marker(m, &hud->xf[i], ox, oy, oz);
                hud->handle[i] = battle_scene_create(hud_res[i], &hud->xf[i], -1, 0x42000);
                scene_node_color_set((s16)hud->handle[i], &marker_color);
                scene_node_hide(hud->handle[i], 1, 0xF);
            }
            place_marker(m, &hud->centre_xf, ox, oy, oz);
            hud->centre = battle_scene_create(hud_res[6], &hud->centre_xf, -1, 0x42000);
            scene_node_color_set((s16)hud->centre, &marker_color);
            scene_node_hide(hud->centre, 1, 0xF);
            hud->step = -1;
            hud->ring_timer = 0.0f;
            hud->scale = pp_rand_float_max(1.5f) + 1.5f;
            break;
        }
        case 1: {
            const MountVec *mount = mount_of(car, w);
            u32 lock_color = 0xFFFF2BFFu;

            ox = mount->v[0] + 0.01f;
            oy = mount->v[1] + 0.65f;
            oz = mount->v[2] + 3.59f;
            icon = 0xD9;
            for (i = 0; i < 5; i++) {
                place_marker(m, &lock->xf[i], ox, oy, oz);
                lock->handle[i] = battle_scene_create(hud_res[i], &lock->xf[i], -1, 0x42000);
                scene_node_color_set((s16)lock->handle[i], &lock_color);
                scene_node_hide(lock->handle[i], 1, 0xF);
            }
            break;
        }
        case 2: icon = 0xDA; break;
        case 3: icon = 0xDB; break;
        case 4: icon = 0xDC; break;
        case 5: icon = 0xDD; break;
        case 6: icon = 0xDE; break;
        case 7: icon = 0xDF; break;
        case 8: return;
        default:
            pp_fault("battle_player_hud: a weapon kind above 8 reads an uninitialised stack word", 0);
            return;
        }
        scene_node_id_set((s16)part->hud_node, ARRAY_AT(texframes, icon).res_id);
        scene_node_pose_set((s16)part->hud_node, mount_of(car, pl->pl_weapon)->v, NULL);
    }

    /* ---- every frame: markers follow the car ---- */
    if (*state == 1) {
        const MountVec *mount = mount_of(car, pl->pl_weapon);

        ox = mount->v[0] + 0.01f;
        oy = mount->v[1] + 0.65f;
        oz = mount->v[2] + 3.59f;
        for (i = 0; i < 5; i++)
            place_marker(m, &lock->xf[i], ox, oy, oz);
        if (lock->active != 0) {
            lock->flash = lock->flash + tick_dt;
            if (0.0333333f <= lock->flash) {
                lock->active = 0;
                for (i = 0; i < 5; i++)
                    scene_node_hide(lock->handle[i], 1, 0xF);
            }
        }
        if ((s8)pl->pl_fire_flash >= 5) {
            s32 idx;
            f32 ang;
            f32 sc;

            lock->active = 1;
            lock->flash = 0.0f;
            show_in_view(pl, lock->handle[0]);
            idx = (s32)pp_rand_float_max(4.0f) + 1;
            ang = pp_rand_float_max(0.5f);
            mat3_rotate_z(ang, ROWS(ARRAY_AT(lock->xf, idx).m));
            sc = pp_rand_float_max(0.75f) + 0.85f;
            mat3_scale((const f32 (*)[3])ARRAY_AT(lock->xf, idx).m, ROWS(ARRAY_AT(lock->xf, idx).m), sc);
            show_in_view(pl, ARRAY_AT(lock->handle, idx));
            idx = idx + 1;
            if (!(idx < 5))
                idx = 1;
            mat3_rotate_z(ang, ROWS(ARRAY_AT(lock->xf, idx).m));
            sc = pp_rand_float_max(0.75f) + 0.85f;
            mat3_scale((const f32 (*)[3])ARRAY_AT(lock->xf, idx).m, ROWS(ARRAY_AT(lock->xf, idx).m), sc);
            show_in_view(pl, ARRAY_AT(lock->handle, idx));
        }
    }
    if (*state != 0)
        return;

    /* ---- state 0: ring markers ---- */
    {
        const MountVec *mount = mount_of(car, pl->pl_weapon);

        ox = mount->v[0] + 0.16f;
        oy = mount->v[1] + 0.48f;
        oz = mount->v[2] + 2.57f;
    }
    for (i = 0; i < 5; i++)
        place_marker(m, &hud->xf[i], ox, oy, oz);
    place_marker(m, &hud->centre_xf, ox, oy, oz);
    if (hud->step != -1) {
        hud->ring_timer = hud->ring_timer - tick_dt;
        if (hud->ring_timer <= 0.0f) {
            hud->ring_timer = 0.0333333f;
            hud->step = (s8)(hud->step + 1);
            if (hud->step >= 5) {
                scene_node_hide(hud->centre, 1, 0xF);
                hud->step = -1;
            } else {
                s32 f;

                hud->frame = (s8)(hud->frame + 1);
                f = hud->frame;
                if (f >= 5) {
                    hud->frame = 0;
                    f = hud->frame;
                }
                battle_node_texture_set(hud->centre, battle_texture((u16)ARRAY_AT(icon_frame, f)));
            }
        }
    }
    if (hud->flash != 0) {
        hud->timer = hud->timer + tick_dt;
        if (0.0666667f <= hud->timer) {
            hud->flash = 0;
            for (i = 0; i < 5; i++)
                scene_node_hide(hud->handle[i], 1, 0xF);
        }
    }
    if ((s8)pl->pl_fire_flash >= 5) {
        f32 rr;

        hud->scale = pp_rand_float_max(1.5f) + 1.5f;
        hud->ring_timer = 0.0333333f;
        hud->step = 0;
        rr = pp_rand_float_max(5.0f);
        hud->frame = (s8)(s32)rr;
        battle_node_texture_set(hud->centre, battle_texture((u16)icon_frame[0]));
        show_in_view(pl, hud->centre);
        hud->flash = 1;
        hud->timer = 0.0f;
        show_in_view(pl, hud->handle[0]);
        for (i = 1; i < 5; i++) {
            f32 a = pp_rand_float_max(1.25f);
            f32 sc;

            mat3_rotate_z(a - 0.5f, ROWS(hud->xf[i].m));
            sc = pp_rand_float_max(0.25f) + 0.4f;
            mat3_scale((const f32 (*)[3])hud->xf[i].m, ROWS(hud->xf[i].m), sc);
            show_in_view(pl, hud->handle[i]);
        }
    }
    mat3_scale((const f32 (*)[3])hud->centre_xf.m, ROWS(hud->centre_xf.m), hud->scale);
}
