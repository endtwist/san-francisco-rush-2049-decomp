/*
 * car_model_appearance_set — applies a car's texture and visibility state to its scene
 * nodes.
 *
 * Takes a player, a mode (13 means hidden car) and an apply flag. When apply is
 * set, mode is not 13 and the car model has bit 16 set in its flags (+232), the
 * car's flags (+2004) and the model's flags are masked with ~16, or with ~96
 * (or unchanged) when the player's config mode byte is 6 and the byte at
 * 0x80146180 + player is 2 (or 1), with thread 0x80034840 stopped meanwhile.
 * It then sets texture ids on the scene nodes of the record at
 * 0x80139320 + player*64: the root gets the id from car_model_texture_get, the
 * body the player's texture entry, the four wheels the fixed entry at
 * 0x801428F8, and the first wheel a texture from the table at 0x80143F74. The
 * root is shown; the body is hidden unless the model's selection byte (+861) is
 * 1. With apply set, the five extras are hidden, and so are the wheels when
 * mode is 13 or the selection is below 2; mode 13 also hides the body and sets
 * bit 16 on the car and model flags.
 *
 * ROM: 0x800B200C (980 bytes)
 */
#include "pp_rt.h"

static void pp_resource_set_object(s16 index, u16 object);
void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply);

static
void pp_resource_set_object(s16 index, u16 object)
{
    {
        pp_st_u16(0x8012E700u + (u32)index * 68u + 20 /*Resource68.object*/, object);
    }
}

void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply)
{
    {
        u32 model;
        u32 slot;
        s32 mask;
        u16 color;
        s16 i;
        if (apply && mode != 13)
            {
                if (pp_ld_u32(0x80152818u + (u32)player * 952u + 232 /*Model952.flags*/) & 16)
                    {
                        pp_call_v(0x8000BD90u, "i", "osStopThread", 1, pp_ai(0x80034840u));
                        if (pp_ld_u8(0x80153E88u + (u32)player * 8u + 7 /*Config8.mode*/) != 6 || pp_ld_s8(0x80146180u + (u32)player * 1u) == 0)
                            mask = ~16;
                        else
                            if (pp_ld_s8(0x80146180u + (u32)player * 1u) == 2)
                                mask = ~96;
                            else
                                mask = -1;
                        pp_st_u32(0x8014A250u + (u32)player * 2056u + 2004 /*Vehicle2056.flags*/, pp_ld_u32(0x8014A250u + (u32)player * 2056u + 2004 /*Vehicle2056.flags*/) & (u32)mask);
                        pp_st_u32(0x80152818u + (u32)player * 952u + 232 /*Model952.flags*/, pp_ld_u32(0x80152818u + (u32)player * 952u + 232 /*Model952.flags*/) & (u32)mask);
                        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x80034840u));
                    }
            }
        model = 0x80152818u + (u32)player * 952u;
        if (model)
            {
            }
        color = (u16)pp_call_i(0x80092B80u, "ii", "car_model_texture_get", 2, pp_ai((u32)player), pp_ai(mode));
        slot = 0x80139320u + (u32)player * 64u;
        pp_resource_set_object((s16)pp_ld_s32(slot + 0 /*Slot64.root*/), color);
        pp_st_s32(model + 244 /*Model952.model*/, pp_ld_s32(slot + 0 /*Slot64.root*/));
        pp_resource_set_object((s16)pp_ld_s32(slot + 16 /*Slot64.body*/), pp_ld_u16(0x801427C2u + (u32)(s16)(player * 3) * 2u));
        for (i = 0; i < 4; i++)
            pp_resource_set_object((s16)pp_ld_s32(0x80139320u + (u32)player * 64u + 28 /*Slot64.wheels*/ + (u32)i * 4u), pp_ld_u16(0x801428F8u));
        if (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6)
            {
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(slot + 28 /*Slot64.wheels*/ + 0 * 4u)), pp_ai(pp_ld_u32(0x80143F74u + (u32)pp_ld_s8(0x8014A250u + (u32)player * 2056u + 15 /*Vehicle2056.type*/) * 4u)), pp_ai((u32)-1));
            }
        else
            {
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(slot + 28 /*Slot64.wheels*/ + 0 * 4u)), pp_ai(pp_ld_u32(0x80143F74u + 13 * 4u)), pp_ai((u32)-1));
            }
        pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(slot + 0 /*Slot64.root*/)), pp_ai(1), pp_ai(15));
        if (pp_ld_s8(model + 861 /*Model952.selection*/) != 1)
            pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(slot + 16 /*Slot64.body*/)), pp_ai(1), pp_ai(15));
        if (apply)
            {
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(slot + 44 /*Slot64.extras*/ + 0 * 4u)), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(slot + 44 /*Slot64.extras*/ + 1 * 4u)), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(slot + 44 /*Slot64.extras*/ + 2 * 4u)), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(slot + 44 /*Slot64.extras*/ + 3 * 4u)), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(slot + 44 /*Slot64.extras*/ + 4 * 4u)), pp_ai(1), pp_ai(15));
                if (mode == 13 || pp_ld_s8(model + 861 /*Model952.selection*/) < 2)
                    {
                        for (i = 0; i < 4; i++)
                            pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x80139320u + (u32)player * 64u + 28 /*Slot64.wheels*/ + (u32)i * 4u)), pp_ai(1), pp_ai(15));
                        if (mode == 13)
                            {
                                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(slot + 16 /*Slot64.body*/)), pp_ai(1), pp_ai(15));
                                pp_call_v(0x8000BD90u, "i", "osStopThread", 1, pp_ai(0x80034840u));
                                pp_st_u32(0x8014A250u + (u32)player * 2056u + 2004 /*Vehicle2056.flags*/, pp_ld_u32(0x8014A250u + (u32)player * 2056u + 2004 /*Vehicle2056.flags*/) | 16);
                                pp_st_u32(model + 232 /*Model952.flags*/, pp_ld_u32(model + 232 /*Model952.flags*/) | 16);
                                pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x80034840u));
                            }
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
