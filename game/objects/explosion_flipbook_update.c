/*
 * explosion_flipbook_update — effect-node callback of the car explosion flipbook.
 *
 * Does nothing while 0x801170FC is non-zero. The effect is freed when the
 * update flag is 0 or the car's active byte is clear. Otherwise the car
 * vector is copied into the scene node's data (+36..+44), the node value
 * counts down by the frame time and each time it expires it is reset to
 * 0x801239C8 and the texture is advanced through the table at 0x80142908
 * (30 frames, then the node is freed). On frame 3 it calls car_explosion_spawn
 * for the car; on frame 4, with fewer than four players and either 0x80156994
 * or 0x8014978C >= 6, it calls the scorch-mark overlay function 0x8038A408
 * with the car position and the car slot (the same s16 the car address was
 * computed from).
 *
 * Native: the node is an EffectNode (count, handle, state = the car, value), the car a CarData, the frame table texframes[164 ...]. The translation of
 * the node's scene object (the Xform that models[handle].obj points at, position floats) is a typed
 * pointer the thunk hands over (the three floats as a local array, written back); the scorch mark is battle_scorch_place, called directly with the car's position member; effect_node_free,
 * scene_node_free and car_explosion_spawn are the converted functions, called directly.
 *
 * ROM: 0x800908A0 (712 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
void pp_car_explosion_spawn(s16 car);
void effect_node_free(EffectNode *node, s32 unlink);
void battle_scorch_place(const f32 *pos, s32 car);   /* battle/battle_scorch_place.c, the battle overlay function 0x8038A408 */
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

void pp_explosion_flipbook_update(EffectNode *node, s16 update, f32 *scene_pos);

/* explosion_flipbook_update @ 0x800908A0 */
void pp_explosion_flipbook_update(EffectNode *node, s16 update, f32 *scene_pos)
{
    if (walk_disable)
        return;
    if (!update || (node->state >= 0 && !NAT_AT(cars, node->state).enabled)) {
        scene_node_free(node->handle, 0, 0);
        node->handle = -1;
        effect_node_free(node, 1);
        return;
    }
    if (node->state >= 0) {
        const CarData *car = &NAT_AT(game_car, node->state);

        if (scene_pos == NULL)
            pp_fault("explosion_flipbook_update: the node's model has no scene object", (u32)node->handle);
        scene_pos[0] = car->pos[0];
        scene_pos[1] = car->pos[1];
        scene_pos[2] = car->pos[2];
    }
    node->value = node->value - tick_dt;
    if (node->state < 0 || node->value <= 0.0f) {
        node->value = unk_801239C8;
        if (node->count == 30) {
            scene_node_free(node->handle, 0, 0);
            node->handle = -1;
            effect_node_free(node, 1);
            return;
        }
        NAT_AT(models, node->handle).id = NAT_AT(texframes, 164 + node->count).tex_id_0;
        node->count = (s16)(node->count + 1);
        if (node->state >= 0) {
            if (num_humans < 4 && (unk_80156994 || track_index >= 6) && node->count == 4)
                battle_scorch_place(NAT_AT(game_car, node->state).pos, (s32)node->state);
            if (node->count == 3)
                pp_car_explosion_spawn(node->state);
        }
    }
}

PPRet pp_thunk_explosion_flipbook_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    EffectNode *node = (EffectNode *)nat_ptr(a[0].v.i);
    f32 local[3];
    f32 *pos = NULL;
    Xform *obj = NULL;

    if ((s16)a[1].v.i != 0 && node->state >= 0 && node->handle >= 0 && node->handle < 600 && models[node->handle].obj != NULL)
        obj = (Xform *)nat_map_host(nat_map_n64(models[node->handle].obj));
    if (obj != NULL) {
        local[0] = obj->pos_x;
        local[1] = obj->pos_y;
        local[2] = obj->pos_z;
        pos = local;
    }
    pp_explosion_flipbook_update(node, (s16)a[1].v.i, pos);
    if (obj != NULL) {
        obj->pos_x = local[0];
        obj->pos_y = local[1];
        obj->pos_z = local[2];
    }
    return r;
}
const PPPortInfo pp_info_explosion_flipbook_update = { "explosion_flipbook_update", 0x800908A0u, "ii", 'v', 32, pp_thunk_explosion_flipbook_update, 'o' };
