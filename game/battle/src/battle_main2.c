/*
 * battle_main2 — the dropped battle bomb object handler.
 *
 * battle_bomb is the handler for a bomb dropped by a player (entity = the effect node that drives the object, event 0 only releases the entity; paused does
 * nothing). On its first call it picks the owner's free slot in the 3-bomb table (with three bombs already placed the oldest is forced to 121 s), probes the ground to
 * orient it, creates its body object and two team-coloured lights, and sets up the state; later calls run the fuse and explosion.
 *
 * ROM: 0x8010C974 (2636 bytes)  battle_bomb
 *
 * Native: the object is a LevelObject entry (flags, node, orientation, blast point, owner, age) with its BombState (the body and light handles, the blink and the two
 * pulse rings); the bombs of a car are bomb_slots[owner]; the scene nodes are models[]. The effect node's `link` word is the object.
 */
#include "battle.h"
#include "native/table.h"

/* the scene node `h` of the models table */
#define NODE(h) (ARRAY_AT(models, (h)))

/* Dropped battle bomb. event 0 -> the entity is released and nothing else. Paused: nothing. First call (flag 1 of the object clear): the owner's table gets the bomb
 * (with 3 bombs already placed the oldest, the largest age above 0, is forced to 121 s); the ground probe at the blast point orients the object; the body object
 * (resource fx_res[5], white) and two lights (fx_res[6], in the team colour, the first 0.75 along row 1 of the orientation, the second a full row) are made, the second
 * hidden; flags |= 3. Every call: the blink timer counts the frame time and at 0.25 the body frame toggles between the neutral and the team cap. Two pulse rings (state
 * < 0 idle; >= 45 restart; else every 1/30 s the light's matrix = orientation * scale, scale += 0.25, state += 1; from 20 the alpha drops by 8 (to >= 1); from 25 the
 * other ring is started if idle). The age counts up. The bomb explodes when flag 2 is clear, flag 4 is set, or the age exceeds 120 s: its list nodes are freed, the owner
 * slot cleared, radial damage (400.0, 1600) only if the age exceeds 120, the blast effect, the objects released, the object freed to the level pool. */
void battle_bomb(EffectNode *entity, s32 event)
{
    LevelObject *s3;
    BombState *s4;
    s32 ring;

    if ((s16)event == 0) {
        effect_node_free(entity, 1);
        return;
    }
    if (walk_disable != 0)
        return;
    s3 = level_object_of(entity->link);   /* the effect node links the pool record: the root element, not the AnimObj or Target view of the same bytes */
    s4 = RECORD_AT(BombState, s3->ctrl);   /* the control word of a bomb object is its state record */
    if (!(s3->flags & 1)) {
        s32 owner = s3->owner;
        BombSlots *tab = &ARRAY_AT(bomb_slots, owner);
        f32 mat[9];
        f32 hit[3];
        u32 color;
        s32 k;

        if (tab->count == 3) {
            s32 oldest = -1;
            f32 age = 0.0f;

            if (tab->bomb[0] != NULL && 0.0f < tab->bomb[0]->age) {
                oldest = 0;
                age = tab->bomb[0]->age;
            }
            if (tab->bomb[1] != NULL && age < tab->bomb[1]->age) {
                oldest = 1;
                age = tab->bomb[1]->age;
            }
            if (tab->bomb[2] != NULL && age < tab->bomb[2]->age) {
                oldest = 2;
                age = tab->bomb[2]->age;
            }
            if (tab->bomb[3] != NULL && age < tab->bomb[3]->age)
                oldest = 3;
            if (oldest != -1) {
                tab->bomb[oldest]->age = 121.0f;
                owner = s3->owner;
                tab = &ARRAY_AT(bomb_slots, owner);
            }
        }
        for (k = 0; k < 4; k++) {
            if (tab->bomb[k] == NULL) {
                tab->bomb[k] = s3;
                ARRAY_AT(bomb_slots, s3->owner).count = ARRAY_AT(bomb_slots, s3->owner).count + 1;
                break;
            }
        }
        if (trk_surface_probe_poly(s3->blast, hit, mat) != NULL) {
            for (k = 0; k < 9; k++)
                s3->uv[k] = mat[k];
        }
        s4->body = battle_scene_create(fx_res[5], NULL, (s16)s3->node, 0x2080);
        color = 0xFFFFFFFFu;
        NODE((s16)s4->body).v3C = color;
        NODE((s16)s3->node).flags = NODE((s16)s3->node).flags | 0x2000u;
        NODE((s16)s3->node).v3C = color;
        battle_node_texture_set((s16)s4->body, battle_texture((u16)team_frame[4]));
        s4->frame = 0;
        s4->blink = 0.0f;
        {
            s32 team = ARRAY_AT(team_table, s3->owner);

            color = battle_color_word(ARRAY_AT(team_light_color, team).r, ARRAY_AT(team_light_color, team).g, ARRAY_AT(team_light_color, team).b, 0xFF);
        }
        (mat3_copy)(s3->uv, s4->ring_xf[0].m);
        (mat3_copy)(s3->uv, s4->ring_xf[1].m);
        s4->ring_xf[0].pos_x = s3->blast[0];
        s4->ring_xf[0].pos_y = s3->blast[1];
        s4->ring_xf[0].pos_z = s3->blast[2];
        s4->ring_xf[0].pos_x = s4->ring_xf[0].m[3] * 0.75f + s4->ring_xf[0].pos_x;
        s4->ring_xf[0].pos_y = s4->ring_xf[0].m[4] * 0.75f + s4->ring_xf[0].pos_y;
        s4->ring_xf[0].pos_z = s4->ring_xf[0].m[5] * 0.75f + s4->ring_xf[0].pos_z;
        s4->ring_xf[1].pos_x = s3->blast[0];
        s4->ring_xf[1].pos_y = s3->blast[1];
        s4->ring_xf[1].pos_z = s3->blast[2];
        s4->ring_xf[1].pos_x = s4->ring_xf[1].m[3] + s4->ring_xf[1].pos_x;
        s4->ring_xf[1].pos_z = s4->ring_xf[1].m[5] + s4->ring_xf[1].pos_z;
        s4->ring_xf[1].pos_y = s4->ring_xf[1].m[4] + s4->ring_xf[1].pos_y;
        s4->light[0] = battle_scene_create(fx_res[6], &s4->ring_xf[0], -1, 0x42000);
        NODE(s4->light[0]).v3C = color;
        s4->light[1] = battle_scene_create(fx_res[6], &s4->ring_xf[1], -1, 0x42000);
        NODE(s4->light[1]).v3C = color;
        s4->ring_alpha[0] = 0xFF;
        s4->ring_alpha[1] = 0xFF;
        s4->ring_state[0] = 0;
        s4->ring_state[1] = -1;
        s4->ring_scale[0] = 1.0f;
        s4->ring_scale[1] = 1.0f;
        s4->ring_timer[0] = 0.0f;
        s4->ring_timer[1] = 0.0f;
        scene_node_hide(s4->light[1], 0, 0xF);
        s3->flags = (u8)(s3->flags | 3u);
    }
    /* blink */
    s4->blink = s4->blink + tick_dt;
    if (0.25f <= s4->blink) {
        if (s4->frame != 0) {
            s4->frame = 0;
            battle_node_texture_set((s16)s4->body, battle_texture((u16)team_frame[4]));
        } else {
            s4->frame = 1;
            battle_node_texture_set((s16)s4->body, battle_texture((u16)ARRAY_AT(team_frame, ARRAY_AT(team_table, s3->owner))));
        }
        s4->blink = 0.0f;
    }
    /* two pulse rings */
    for (ring = 0; ring < 2; ring++) {
        s32 state = s4->ring_state[ring];
        f32 f0;

        if (state < 0)
            continue;
        if (!(state < 0x2D)) {
            s4->ring_scale[ring] = 1.0f;
            s4->ring_alpha[ring] = 0xFF;
            NODE((s16)s4->light[ring]).alpha = 0xFF;
            (mat3_copy)(s3->uv, s4->ring_xf[ring].m);
            s4->ring_state[ring] = -1;
            scene_node_hide(s4->light[ring], 0, 0xF);
            continue;
        }
        f0 = s4->ring_timer[ring];
        if (0.0333333f <= f0) {
            s32 k;

            (mat3_copy)(s3->uv, s4->ring_xf[ring].m);
            for (k = 0; k < 9; k++)
                s4->ring_xf[ring].m[k] = s4->ring_xf[ring].m[k] * s4->ring_scale[ring];
            s4->ring_timer[ring] = 0.0f;
            s4->ring_scale[ring] = s4->ring_scale[ring] + 0.25f;
            s4->ring_state[ring] = (s8)(s4->ring_state[ring] + 1);
            f0 = s4->ring_timer[ring];
        }
        s4->ring_timer[ring] = f0 + tick_dt;
        state = s4->ring_state[ring];
        if (!(state < 0x14)) {
            u32 alpha = s4->ring_alpha[ring];

            if (!((s32)alpha < 9)) {
                alpha = (alpha - 8) & 0xFFu;
                s4->ring_alpha[ring] = (u8)alpha;
            }
            NODE((s16)s4->light[ring]).alpha = (u8)alpha;
            state = s4->ring_state[ring];
        }
        if (!(state < 0x19)) {
            s32 other = (ring == 0);

            if (s4->ring_state[other] < 0) {
                s4->ring_state[other] = 0;
                scene_node_show(s4->light[other], 0, 0xF);
            }
        }
    }
    /* age; explosion */
    s3->age = s3->age + tick_dt;
    {
        u32 fl = s3->flags;

        if ((fl & 2) && !(fl & 4) && !(120.0f < s3->age))
            return;
    }
    {
        ObjNode *node = obj_pool.active;
        BombSlots *tab;
        s32 k;
        s32 *const handles[3] = { &s4->light[0], &s4->light[1], &s4->body };
        s32 i;

        while (node != NULL) {
            ObjNode *next = node->link;

            if ((const void *)node->obj == (const void *)s3)
                host_pool_node_remove((HostPool *)&obj_pool, node);
            node = next;
        }
        tab = &ARRAY_AT(bomb_slots, s3->owner);
        for (k = 0; k != 4; k++) {
            if (tab->bomb[k] == s3) {
                tab->bomb[k] = NULL;
                tab->count = tab->count - 1;
                break;
            }
        }
        if (120.0f < s3->age)
            battle_radial_damage(s3->blast, s3->blast, s3->owner, 400.0f, 0x640);
        pp_blast_effect_spawn(s3->blast, 0, 0.4f, 1);
        for (i = 0; i < 3; i++) {
            if (*handles[i] != -1) {
                scene_node_free((s16)*handles[i], 0, 0);
                *handles[i] = -1;
            }
        }
        s4->unused = 0;
        scene_node_free((s16)s3->node, 0, 0);
        s3->flags = 0;
        host_pool_node_remove((HostPool *)&level_obj_pool, s3);
        effect_node_free(entity, 1);
    }
}
