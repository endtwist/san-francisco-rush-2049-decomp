/*
 * battle_main — battle object handlers that live in the main image: pickups and mines.
 *
 * battle_pickup_handler is the pickup object handler (pool entries of 112 bytes, e.g. the 16 battle pickups): untouched it only bumps a counter and updates the
 * model; touched it gives the toucher a weapon by type (350 to 360: weapons 0 to 7 with ammo 20, 100, 20, 3, 3, 5, 20, 5; 353 health 800; 354 armour; 359 shield
 * bubble), after the feedback call. battle_mine_trigger is the contact-mine trigger on an object. battle_health_respawn and battle_shield_respawn respawn the health
 * and shield pickups after a random delay. battle_pickups_frame is the per-frame pickup and armour pass (called after battle_frame in battle mode) and
 * battle_pickup_setup builds the pickup table from the object list entries flagged 0x20.
 *
 * ROM: 0x8010D3C0 (704 bytes)  battle_pickup_handler
 * ROM: 0x8010C7F4 (384 bytes)  battle_mine_trigger
 * ROM: 0x80390D38 (552 bytes)  battle_health_respawn
 * ROM: 0x80390B10 (552 bytes)  battle_shield_respawn
 * ROM: 0x80390F60 (988 bytes)  battle_pickups_frame
 * ROM: 0x8039133C (340 bytes)  battle_pickup_setup
 *
 * Native: the objects are LevelObject entries (flags, node, model row, kind, position, victim / owner player), the players CarData records, the cars Car records;
 * the pickup table is pick_tab with its slot records (PickSlots).
 */
#include "battle.h"
#include "native/nat_heap.h"

s32 car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);   /* audio/car_sfx_play_at.c */

/* Pickup object handler. Untouched (flag 4 clear): the pickup count goes up, flag 2 clears, the model is hidden, flag 0x20 is set. Touched: flags 2 and 4 clear; a player
 * whose flags_E8 has bit 0x10 only marks flag 2; else the feedback sound plays and by type: 350 / 351 / 352 / 355 / 356 / 357 / 358 / 360 give weapon 0 / 1 / 2 / 3 / 4 /
 * 5 / 6 / 7 with ammo battle_pickup.ammo[w] (the same weapon adds ammo), 353 sets the health to 800, 354 the armour (flag 1, 30 s, alpha 0xFF, fade 0.666667), 359 the
 * shield bubble (flags 0xA, phase timers 0.0333 / 0.05), any other type weapon 1. Weapon 5 (boost) raises the car's top speed by 3.0 from the per-model bounds
 * (restored by battle_frame when the weapon is dropped). */
void battle_pickup_handler(LevelObject *obj)
{
    u32 v1 = obj->flags;
    s32 p;
    s32 kind;
    s32 ammo;
    CarData *pl;
    Car *car;

    if (!(v1 & 4u)) {
        u32 t9;

        battle_counter_inc();
        t9 = obj->flags;
        obj->flags = (u8)(t9 & 0xFFFDu);
        scene_node_hide(obj->node, 0, 0xF);
        obj->flags = (u8)((t9 & 0xFFFDu) | 0x20u);
        return;
    }
    p = obj->victim;
    pl = BATTLE_PLAYER(p);
    obj->flags = (u8)(v1 & 0xFFFFFFF9u);
    car = BATTLE_CAR(p);
    if (pl->flags & 0x10u) {
        obj->flags = (u8)((v1 & 0xFFFFFFF9u) | 2u);
        return;
    }
    car_sfx_play_at(NAT_AT(object_models, obj->model).trackA, p, obj->pos, 2);
    switch (obj->kind - 350) {
    case 0:  kind = 0; ammo = battle_pickup.ammo[0]; break;
    case 1:  kind = 1; ammo = battle_pickup.ammo[1]; break;
    case 2:  kind = 2; ammo = battle_pickup.ammo[2]; break;
    case 3:
        pl->pl_health = 0x320;
        return;
    case 4:
        pl->pl_flags = pl->pl_flags | 1u;
        pl->pl_armour_state = 1;
        pl->pl_status_time = 30.0f;
        pl->pl_armour_alpha = 0xFF;
        pl->pl_armour_fade_time = 0.666667f;
        return;
    case 5:  kind = 3; ammo = battle_pickup.ammo[3]; break;
    case 6:  kind = 4; ammo = battle_pickup.ammo[4]; break;
    case 7:  kind = 5; ammo = battle_pickup.ammo[5]; break;
    case 8:  kind = 6; ammo = battle_pickup.ammo[6]; break;
    case 9:
        pl->pl_flags = pl->pl_flags | 0xAu;
        pl->pl_shield_phase_time = 0.0333333f;
        pl->pl_shield_spin = 0.0f;
        pl->pl_shield_scale = 0.05f;
        return;
    case 10: kind = 7; ammo = battle_pickup.ammo[7]; break;
    default: kind = 1; ammo = battle_pickup.ammo[1]; break;
    }
    if (kind == pl->pl_weapon) {
        pl->pl_ammo = (s8)(pl->pl_ammo + ammo);
    } else {
        pl->pl_weapon = (s8)kind;
        pl->pl_ammo = (s8)ammo;
    }
    if (kind == 5) {
        const bounds_t *b = &NAT_AT(bounds, car->car_type);
        f32 f0 = b->front + 3.0f;
        f32 f2;
        f32 f14;

        car->BODYR_1_z = f0;
        car->BODYR_0_z = f0;
        f2 = b->rear;
        f14 = f2 < f0 ? car->BODYR_0_z : f2;
        car->colrad = sqrtf((f14 * f14 + b->side * b->side) + b->height * b->height);
    }
}

/* Contact-mine trigger on an object (victim player, owner player, blast point): a victim with a dead car is ignored; a shielded (weapon 5) victim takes 280 if the blast
 * is in front (local z >= 0 in its frame), else 800; others take 800 (from the owner). Then flag 2 clears and the feedback sound plays. */
void battle_mine_trigger(LevelObject *obj)
{
    s32 v = obj->victim;
    CarData *pl;

    if (BATTLE_CAR(v)->enabled != 0)
        return;
    pl = BATTLE_PLAYER(v);
    if (pl->pl_weapon == 5) {
        f32 rel[3];
        f32 out[3];

        rel[0] = obj->blast[0] - pl->pos[0];
        rel[1] = obj->blast[1] - pl->pos[1];
        rel[2] = obj->blast[2] - pl->pos[2];
        mat3_mul_vec3(rel, out, pl->matrix);
        if (0.0f <= out[2])
            battle_apply_damage(BATTLE_PLAYER(obj->owner), pl, 0x118);
        else
            battle_apply_damage(BATTLE_PLAYER(obj->owner), pl, 0x320);
    } else {
        battle_apply_damage(BATTLE_PLAYER(obj->owner), pl, 0x320);
    }
    obj->flags = (u8)(obj->flags & 0xFDu);
    car_sfx_play_at(NAT_AT(object_models, obj->model).trackA, obj->victim, obj->pos, 2);
}

/* Pickup respawn managers (image B). While the live pickup's object keeps flag 2 nothing happens; when it loses the flag (taken) the timer restarts at rand(rnd) + base
 * and the slot tags are rotated (timer -2.0 = waiting for the pickup to be taken); when the timer runs out a random eligible slot (tag not the marker, eligible == 1, linear
 * probe from rand(count)) gets the pickup: object flag 2, kind `type`, model sprite `model_id`, shown. */
static void pickup_respawn(f32 *timer, s8 *slot_index, s32 marker, s32 type, u16 model_id, f32 rnd, f32 base)
{
    f32 f0 = *timer;

    if (-2.0f == f0) {
        LevelObject *obj = NAT_AT(pick_tab.slots->slot, *slot_index).obj;
        s32 n;
        s32 v1;
        s32 k;

        if (obj->flags & 2u)
            return;
        *timer = pp_rand_float_max(rnd) + base;
        n = pick_tab.count;
        for (v1 = 0, k = 0; v1 < n; k++) {
            v1++;
            if (NAT_AT(pick_tab.slots->slot, k).tag == marker) {
                NAT_AT(pick_tab.slots->slot, k).tag = 1;
                n = pick_tab.count;
            }
        }
        NAT_AT(pick_tab.slots->slot, *slot_index).tag = (s16)marker;
        NAT_AT(pick_tab.slots->slot, *slot_index).eligible = 1;
        return;
    }
    *timer = f0 - tick_dt;
    if (!(*timer < 0.0f))
        return;
    {
        s32 v1 = (s32)pp_rand_float_max((f32)pick_tab.count);
        PickSlot *e;
        LevelObject *o;

        e = &NAT_AT(pick_tab.slots->slot, v1);
        while (!(e->eligible == 1 && e->tag != marker)) {
            v1++;
            if (!(v1 < pick_tab.count))
                v1 = 0;
            e = &NAT_AT(pick_tab.slots->slot, v1);
        }
        *slot_index = (s8)v1;
        e->tag = 1;
        e->eligible = (s16)marker;
        o = e->obj;
        o->flags = (u8)(o->flags | 2u);
        o->kind = (s16)type;
        scene_node_id_set((s16)o->node, model_id);
        scene_node_show(o->node, 0, 0xF);
        *timer = -2.0f;
    }
}

/* health pickup (type 353), rand(10) + 5 s, marker 4, model sprite 353 */
void battle_health_respawn(void)
{
    pickup_respawn(&pick_tab.timer_health, &pick_tab.slot_health, 4, 0x161, NAT_AT(texframes, 353).res_id, 10.0f, 5.0f);
}

/* shield pickup (type 359), rand(60) + 90 s, marker 3, model sprite 359 */
void battle_shield_respawn(void)
{
    pickup_respawn(&pick_tab.timer_shield, &pick_tab.slot_shield, 3, 0x167, NAT_AT(texframes, 359).res_id, 60.0f, 90.0f);
}

/* Battle pickup / armour pass (after battle_frame in game mode 6): health and shield respawn, then for each human player with armour (flag 1) the flash state
 * (1 fade-in: alpha -= 8 down to 0x10 -> state 3; 3 steady: alpha from the flash table by the countdown; other: fade-out +8 up to 0xFF, then the armour clears) on the
 * fade timer; the countdown counts down; then the armour pickup respawn (type 354, rand(60) + 90 s, marker 2, model sprite 354). */
void battle_pickups_frame(void)
{
    static const u8 flash_alpha[8] = { 0x10, 0x20, 0x40, 0x60, 0x70, 0x90, 0xB0, 0xB0 };
    s32 i;

    battle_health_respawn();
    battle_shield_respawn();
    for (i = 0; i < num_humans; i++) {
        CarData *pl = BATTLE_PLAYER(i);
        s32 v1;

        if (pl->pl_flags & 1u) {
            v1 = pl->pl_armour_state;
            if (v1 == 3) {
                pl->pl_armour_alpha = NAT_AT(flash_alpha, (s8)pl->pl_fire_flash);
            } else if (v1 == 1) {
                f32 t = pl->pl_armour_fade_time;

                pl->pl_fire_flash = 0;
                if (0.0f < t) {
                    u32 a = pl->pl_armour_alpha - 8u;

                    pl->pl_armour_alpha = (u8)a;
                    if ((a & 0xFFu) < 0x11) {
                        pl->pl_armour_alpha = 0x10;
                        pl->pl_armour_state = 3;
                    }
                    pl->pl_armour_fade_time = pl->pl_armour_fade_time - tick_dt;
                } else {
                    pl->pl_armour_state = 3;
                }
            } else {
                f32 t = pl->pl_armour_fade_time;

                pl->pl_fire_flash = 0;
                if (0.0f < t) {
                    s32 a = pl->pl_armour_alpha + 8;

                    pl->pl_armour_alpha = a < 0x100 ? (u8)a : 0xFF;
                    pl->pl_armour_fade_time = pl->pl_armour_fade_time - tick_dt;
                } else {
                    u32 f = pl->pl_flags;

                    pl->pl_armour_state = 0;
                    pl->pl_flags = f & 0xFFFFFFFEu;
                }
            }
        }
        v1 = (s8)pl->pl_fire_flash;
        if (v1 > 0)
            pl->pl_fire_flash = (u8)(v1 - 1);
    }
    pickup_respawn(&pick_tab.timer_armour, &pick_tab.slot_armour, 2, 0x162, NAT_AT(texframes, 354).res_id, 60.0f, 90.0f);
}

/* Pickup table setup (at race start): keep_array == 0 allocates the slot array (count * 8 bytes of the game heap); every object of the level list with flag 0x20
 * becomes a slot (object, tag 1, eligible 1); the first respawn timers: health rand(10) + 5, armour / shield rand(45) + 15, and one of armour / shield gets +45 by a
 * coin flip (rand(1) > 0.5 -> shield). */
void battle_pickup_setup(s32 keep_array)
{
    LevelObject *o;
    s32 n = 0;

    if (keep_array == 0) {
        u32 bytes = (u32)(pick_tab.count * 8);
        pick_tab.slots = (PickSlots *)nat_heap_alloc_table(NULL, NAT_SID_PickSlots, bytes);   /* heap_alloc(count * 8): count slots, slot[count..] lie past it */   /* count slots: the record is the bytes allocated, slot[count..] lie past it */
    }
    for (o = level_obj_pool.active; o != NULL; o = o->next) {
        if (o->flags & 0x20u) {
            PickSlot *slot = &NAT_AT(pick_tab.slots->slot, n);

            n++;
            slot->obj = o;
            slot->tag = 1;
            slot->eligible = 1;
        }
    }
    pick_tab.timer_health = pp_rand_float_max(10.0f) + 5.0f;
    pick_tab.timer_armour = pp_rand_float_max(45.0f) + 15.0f;
    pick_tab.timer_shield = pp_rand_float_max(45.0f) + 15.0f;
    if (0.5f < pp_rand_float_max(1.0f))
        pick_tab.timer_shield = pick_tab.timer_shield + 45.0f;
    else
        pick_tab.timer_armour = pick_tab.timer_armour + 45.0f;
}
