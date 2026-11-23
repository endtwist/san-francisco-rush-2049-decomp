/*
 * car_model_appearance_set — applies a car's texture and visibility state to its scene nodes.
 *
 * Takes a player, a mode (13 means hidden car) and an apply flag. When apply is set, mode is not 13 and the car model has bit 16 set in its flags,
 * the car's flags and the model's flags are masked with ~16, or with ~96 (or unchanged) when the player's slot kind is 6 and the pad kind of the
 * player is 2 (or 1), with the game thread stopped meanwhile. It then sets texture ids on the scene nodes of the player's part-slot record: the
 * root gets the id from car_model_texture_get, the body the player's texture entry, the four wheels the detail model, and the first wheel a texture
 * from the variant table. The root is shown; the body is hidden unless the model's render state is 1. With apply set, the five extras are hidden,
 * and so are the wheels when mode is 13 or the render state is below 2; mode 13 also hides the body and sets bit 16 on the car and model flags.
 *
 * ROM: 0x800B200C (980 bytes)
 * Native: the pad kinds of the four players are four scalars in the model (padkind[0], padkind_1 .. padkind_3); the detail model id is
 * the word the model carries as the last (156th) entry of texframes; the game thread is named by its thread record (the platform calls
 * osStopThread / osStartThread are registry calls on the emulated kernel and take its address until the kernel is native).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "native/nat_platform.h"

OSThread *boot_game_thread(void);   /* boot/boot_spine.c: the game thread */
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
u16 car_model_texture_get(s16 car, u8 part);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);

void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply);

#define GAME_THREAD boot_game_thread()   /* the OSThread of the game loop, which reads these flag words */
#define CAR_DETAIL_MODEL_ID texframes[156].res_id   /* car_models.detail_model_id */

static s8 pad_kind(s32 player)
{
    switch (nat_index(player, 4, __LINE__)) {
    case 0: return padkind[0];
    case 1: return (s8)padkind_1;
    case 2: return (s8)padkind_2;
    default: return (s8)padkind_3;
    }
}

static void resource_set_object(s16 index, u16 object)
{
    NAT_AT(models, index).id = object;
}

void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply)
{
    CarData *model = &NAT_AT(game_car, player);
    Car *car = &NAT_AT(cars, player);
    CarPartSlot *slot = &NAT_AT(car_part_slots, player);
    s32 mask;
    u16 color;
    s16 i;

    if (apply && mode != 13) {
        if (model->flags & 16) {
            osStopThread(GAME_THREAD);
            if (NAT_AT(slots, player).kind != 6 || pad_kind(player) == 0)
                mask = ~16;
            else if (pad_kind(player) == 2)
                mask = ~96;
            else
                mask = -1;
            car->flags &= (u32)mask;
            model->flags &= (u32)mask;
            osStartThread(GAME_THREAD);
        }
    }
    color = (u16)car_model_texture_get(player, mode);
    resource_set_object((s16)slot->model_nodes[0], color);
    model->objnum = slot->model_nodes[0];
    resource_set_object((s16)slot->companion_node_a, NAT_AT(texframes, (s16)(player * 3) + 1).res_id);
    for (i = 0; i < 4; i++)
        resource_set_object((s16)slot->details_1C_[i], CAR_DETAIL_MODEL_ID);
    if (expansion_pak || track_index >= 6)
        pp_scene_node_tex_set((s16)slot->details_1C_[0], NAT_AT(texdef_ref, 3 + car->body_type).def, -1);
    else
        pp_scene_node_tex_set((s16)slot->details_1C_[0], texdef_ref[16].def, -1);
    scene_node_show(slot->model_nodes[0], 1, 15);
    if (model->render_state != 1)
        scene_node_hide(slot->companion_node_a, 1, 15);
    if (apply) {
        for (i = 0; i < 5; i++)
            scene_node_hide(slot->details_1C_[4 + i], 1, 15);
        if (mode == 13 || model->render_state < 2) {
            for (i = 0; i < 4; i++)
                scene_node_hide(slot->details_1C_[i], 1, 15);
            if (mode == 13) {
                scene_node_hide(slot->companion_node_a, 1, 15);
                osStopThread(GAME_THREAD);
                car->flags |= 16;
                model->flags |= 16;
                osStartThread(GAME_THREAD);
            }
        }
    }
}

PPRet pp_thunk_car_model_appearance_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_appearance_set((s16)a[0].v.i, (u8)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_appearance_set = { "car_model_appearance_set", 0x800B200Cu, "iii", 'v', 32, pp_thunk_car_model_appearance_set, 'g' };
