/*
 * PhysicsObjectList_Update — runs the callback of every record on the
 * effect-animation list, then updates the audio voices.
 *
 * Walks the list headed at 0x801391F0 (the records linked there by the
 * object-node initialiser); for each record whose callback at +20 is set,
 * calls it with (record, 1). The next pointer is read before the call.
 * Ends with a call to skid_marks_fade.
 *
 * Native: the list is freelist, an EffectNode chain (effect_node_pool). The callback word of a node (+20) is a ROM entry address written by the units that
 * start an effect (explosion, flipbook, coin, rotation, track prop, animated object: the writers store the literal entry or the entry of an object
 * model row), so this is the one place that turns the word back into a function: the table below names the eleven units that are effect-node callbacks,
 * all natives called directly with (node, 1); a word that names no unit of the table is a fault. The word stays an address until the model carries a
 * dispatch id for it (nat_dispatch.h lists the holders; the generator and serializer do not carry this one).
 * skid_marks_fade is the native function, called directly.
 *
 * ROM: 0x800B0868 (116 bytes)
 * dc-direct: 0x800B066C=audio/skid_marks_fade.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_skid_marks_fade(void);
void car_explosion_particles_update(EffectNode *node, s16 mode);
void pp_object_rotate_by_velocity_update(EffectNode *node, s16 mode);
void pp_track_prop_sound_init(EffectNode *node, s16 mode);
void pp_explosion_flipbook_update(EffectNode *node, s16 update, f32 *scene_pos);
void pp_coin_object_update(EffectNode *node, s16 update);
void explosion_ring_update(EffectNode *node, s16 update);
void pp_object_rotate_countdown_update(EffectNode *node, s16 mode);
void pp_debris_object_update(EffectNode *node, s16 mode);
void pp_track_prop_car_match_update(EffectNode *node, s16 on);
void pp_effect_node_texture_anim_step(EffectNode *obj, s16 mode);
void anim_object_update(EffectNode *task, s32 flag);   /* frontend/fe10_attract.c */

void PhysicsObjectList_Update(void);

typedef void (*EffectNodeCallback)(EffectNode *node, s16 update);

/* the flipbook update moves its scene node: the node's position goes in as a local and comes back out */
static void flipbook_update(EffectNode *node, s16 update)
{
    f32 local[3];
    f32 *pos = NULL;
    Xform *obj = NULL;

    if (update != 0 && node->state >= 0 && node->handle >= 0 && node->handle < 600 && models[node->handle].obj != NULL)
        obj = models[node->handle].obj;
    if (obj != NULL) {
        local[0] = obj->pos_x;
        local[1] = obj->pos_y;
        local[2] = obj->pos_z;
        pos = local;
    }
    pp_explosion_flipbook_update(node, update, pos);
    if (obj != NULL) {
        obj->pos_x = local[0];
        obj->pos_y = local[1];
        obj->pos_z = local[2];
    }
}

static void anim_object_task(EffectNode *node, s16 update)
{
    anim_object_update(node, update);
}

/* the units that run as the callback of an effect node, by the ROM entry the node's word holds */
static const struct { u32 entry; EffectNodeCallback run; } effect_node_callbacks[] = {
    { 0x800908A0u, flipbook_update },                          /* explosion_flipbook_update */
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

/* PhysicsObjectList_Update @ 0x800B0868 */
void PhysicsObjectList_Update(void)
{
    EffectNode *node = freelist;
    EffectNode *next = node ? node->next : NULL;

    while (node != NULL) {
        u32 callback = node->unk_14;

        if (callback != 0)
            effect_node_run(node, callback);
        node = next;
        if (next != NULL)
            next = node->next;
    }
    pp_skid_marks_fade();
}

PPRet pp_thunk_PhysicsObjectList_Update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    PhysicsObjectList_Update();
    return r;
}
const PPPortInfo pp_info_PhysicsObjectList_Update = { "PhysicsObjectList_Update", 0x800B0868u, "", 'v', 32, pp_thunk_PhysicsObjectList_Update, 'g' };
