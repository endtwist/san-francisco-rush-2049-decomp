/*
 * PhysicsObjectList_Update -- runs the callback of every record on the effect-animation list, then updates the audio voices.
 *
 * Walks the list headed at freelist (an EffectNode chain, effect_node_pool, linked by the object-node initialiser); for each record whose callback is
 * set, calls it with (record, 1). The next pointer is read before the call. Ends with a call to skid_marks_fade.
 *
 * The callback word of a node is written by the units that start an effect (explosion, flipbook, coin, rotation, track prop, animated object), so this
 * is the one place that turns the word back into a function: the table below names the eleven units that are effect-node callbacks, all called
 * directly with (node, 1); a word that names no unit of the table is a fault. The word stays an address until the model carries a dispatch id for it
 * (nat_dispatch.h lists the holders).
 *
 * ROM: 0x800B0868
 */
#include "native/types.h"

void pp_skid_marks_fade(void);
void car_explosion_particles_update(EffectNode *node, s16 mode);
void pp_object_rotate_by_velocity_update(EffectNode *node, s16 mode);
void pp_track_prop_sound_init(EffectNode *node, s16 mode);
void pp_explosion_flipbook_update(EffectNode *node, s16 update);
void pp_coin_object_update(EffectNode *node, s16 update);
void explosion_ring_update(EffectNode *node, s16 update);
void pp_object_rotate_countdown_update(EffectNode *node, s16 mode);
void pp_debris_object_update(EffectNode *node, s16 mode);
void pp_track_prop_car_match_update(EffectNode *node, s16 on);
void pp_effect_node_texture_anim_step(EffectNode *obj, s16 mode);
void anim_object_update(EffectNode *task, s32 flag);   /* frontend/fe10_attract.c */

void PhysicsObjectList_Update(void);

typedef void (*EffectNodeCallback)(EffectNode *node, s16 update);

static void anim_object_task(EffectNode *node, s16 update)
{
    anim_object_update(node, update);
}

/* the units that run as the callback of an effect node, by the entry the node's word holds */
static const struct { u32 entry; EffectNodeCallback run; } effect_node_callbacks[] = {
    { 0x800908A0u, pp_explosion_flipbook_update },
    { 0x80090B68u, explosion_ring_update },
    { 0x80090FECu, car_explosion_particles_update },
    { 0x80094888u, pp_effect_node_texture_anim_step },
    { 0x800C0AC0u, anim_object_task },                         /* anim_object_update */
    { 0x8010D680u, pp_track_prop_car_match_update },
    { 0x8010D85Cu, pp_track_prop_sound_init },
    { 0x8010E0FCu, pp_coin_object_update },
    { 0x8010E4E4u, pp_debris_object_update },
    { 0x8010E694u, pp_object_rotate_by_velocity_update },
    { 0x8010E828u, pp_object_rotate_countdown_update },
};

static void effect_node_run(EffectNode *node, u32 entry)
{
    u32 i;

    for (i = 0; i < sizeof effect_node_callbacks / sizeof effect_node_callbacks[0]; i++) {
        if (effect_node_callbacks[i].entry == entry) {
            effect_node_callbacks[i].run(node, 1);
            return;
        }
    }
    pp_fault("effect node callback is not a unit of the effect-node table", entry);
}

void PhysicsObjectList_Update(void)
{
    EffectNode *node = freelist;
    EffectNode *next = node ? node->next : NULL;

    while (node != NULL) {
        u32 callback = node->callback;

        if (callback != 0)
            effect_node_run(node, callback);
        node = next;
        if (next != NULL)
            next = node->next;
    }
    pp_skid_marks_fade();
}
