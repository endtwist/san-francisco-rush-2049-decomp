/*
 * car_model_build — builds the model instances of one car.
 *
 * Creates the car's model instances through the model creator at ROM
 * 0x800AF5E0: a root, a secondary part and the body (resource ids from
 * the table at 0x801427C0, three per car), then four detail parts and,
 * when mode is non-zero, five more (resources 0x801428F8 / 0x80142944).
 * Sets the body and detail textures (tables at 0x80151AE8, 0x8011ADC0,
 * 0x80143F74, 0x80143FA8) and the model's two texture words. In mode 0
 * the extra five detail handles are set to -1. In a non-zero mode it also
 * sets the player record's colour (255) and texture words, and makes a
 * call (ROM 0x800B10D4) with the car's tune, variant and style bytes.
 * Finishes with car_parts_color_set (ROM 0x80092FE0) using 0x8011AE58.
 *
 * ROM: 0x800B15B4 (1428 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_car_model_build(s16 index, s16 palette, s32 mode);

void pp_car_model_build(s16 index, s16 palette, s32 mode)
{
    {
        s16 j;
        f32 x;
        f32 y;
        f32 z;
        u32 refl_flag;
        u32 handles;
        u32 resources;
        s16 resource_index;
        u32 base;
        u32 flags;
        s32 offset;
        u16 texture;
        u32 model;
        u32 pair;
        s32 variant;
        s32 car;
        u32 state;
        u32 vehicle;
        u32 values;
        offset = LD(g_num_humans) == 1 || mode == 0 ? 0 : 5;
        base = (u32)((!mode ? 262148 : 0) | 8192);
        resource_index = (s16)(index * 3);
        resources = 0x801427C0u + (u32)resource_index * 2u;
        handles = 0x80139320u + (u32)index * 64u;
        pp_st_s32(handles + 0 /*.root*/ + 0 /*.value*/, scene_node_create_owned(pp_ld_u16(resources + 0 * 2u), palette, (s16)-1, base | 24, index, 0, mode));
        pp_st_s32(handles + 16 /*.secondary*/ + 0 /*.value*/, scene_node_create_owned(pp_ld_u16(resources + 1 * 2u), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), base | 128, index, (s16)-1, mode));
        pp_st_s32(handles + 20 /*.body*/ + 0 /*.value*/, scene_node_create_owned(pp_ld_u16(resources + 2 * 2u), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), base | 2637952, index, (s16)-1, mode));
        texture = pp_ld_u16(0x8016137Au);
        scene_node_tex_set(pp_ld_s16(handles + 20 /*.body*/ + 0 /*.parts*/ + 2 /*.id*/), LD(arr_80151AE8, texture >> 10, first) + (u32)((texture & 1023) * 36) * 1u, -1);
        model = 0x8012E700u + (u32)pp_ld_s16(handles + 20 /*.body*/ + 0 /*.parts*/ + 2 /*.id*/) * 68u;
        if (!mode)
            {
                pp_st_u32(model + 60 /*.texture0*/, pp_ld_u32(0x8011AE58u));
                pp_st_u32(model + 64 /*.texture1*/, pp_ld_u32(0x8011AE58u));
            }
        else
            {
                pair = 0x8011ADC0u + (u32)LD(g_track_index) * 8u;
                pp_st_u32(model + 60 /*.texture0*/, pp_ld_u32(pair + 0 /*.first*/));
                pp_st_u32(model + 64 /*.texture1*/, pp_ld_u32(pair + 4 /*.second*/));
            }
        if (!mode)
            flags = (u32)(offset | 262144 | 8196 | 8192);
        else
            {
                variant = LD(g_num_humans) == 1 ? 0 : 5;
                flags = (u32)(variant | offset | 8192);
            }
        pp_st_s32(handles + 28 /*.details*/ + 0 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), flags, index, 3, mode));
        pp_st_s32(handles + 28 /*.details*/ + 1 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), flags, index, 4, mode));
        pp_st_s32(handles + 28 /*.details*/ + 2 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), flags, index, 5, mode));
        pp_st_s32(handles + 28 /*.details*/ + 3 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), flags, index, 6, mode));
        if (pp_ld_s8(0x80156994u) || LD(g_track_index) >= 6)
            {
                car = pp_rem_s32(index, 13);
                variant = LD(slots, car, kind) == 6 ? car + 1 : 0;
                scene_node_tex_set(pp_ld_s16(handles + 28 /*.details*/ + 0 * 4u + 0 /*.parts*/ + 2 /*.id*/), LD(car_variant_tex, pp_ld_s8(0x8011157Cu + (u32)(variant * 13 + car) * 1u), tex), -1);
            }
        else
            scene_node_tex_set(pp_ld_s16(handles + 28 /*.details*/ + 0 * 4u + 0 /*.parts*/ + 2 /*.id*/), pp_ld_u32(0x80143FA8u), -1);
        if (mode)
            {
                pp_st_s32(handles + 28 /*.details*/ + 4 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.extra_detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), 3840, index, 7, mode));
                pp_st_s32(handles + 28 /*.details*/ + 5 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.extra_detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), 3840, index, 8, mode));
                pp_st_s32(handles + 28 /*.details*/ + 6 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.extra_detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), 3840, index, 9, mode));
                pp_st_s32(handles + 28 /*.details*/ + 7 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.extra_detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), 3840, index, 10, mode));
                pp_st_s32(handles + 28 /*.details*/ + 8 * 4u + 0 /*.value*/, scene_node_create_owned(LD(car_models.extra_detail_model_id), palette, (s16)pp_ld_s32(handles + 0 /*.root*/ + 0 /*.value*/), 3840, index, 11, mode));
            }
        else
            {
                pp_st_s32(handles + 28 /*.details*/ + 4 * 4u + 0 /*.value*/, -1);
                pp_st_s32(handles + 28 /*.details*/ + 5 * 4u + 0 /*.value*/, -1);
                pp_st_s32(handles + 28 /*.details*/ + 6 * 4u + 0 /*.value*/, -1);
                pp_st_s32(handles + 28 /*.details*/ + 7 * 4u + 0 /*.value*/, -1);
                pp_st_s32(handles + 28 /*.details*/ + 8 * 4u + 0 /*.value*/, -1);
            }
        if (mode)
            {
                state = 0x80152818u + (u32)index * 952u;
                pp_st_s32(state + 864 /*.color*/, 255);
                values = pp_ld_u32(0x8011AF90u + (u32)LD(g_track_index) * 4u);
                pp_st_s32(state + 844 /*.texture0*/, pp_ld_s32(values));
                pp_st_s32(state + 848 /*.texture1*/, pp_ld_s32(values));
                vehicle = 0x8014A250u + (u32)index * 2056u;
                car_paint_palette_build(index, LD(slots, index, model), pp_ld_u8(vehicle + 1997 /*.tune*/), pp_ld_u8(vehicle + 1998 /*.variant*/), pp_ld_u8(vehicle + 1999 /*.style*/));
            }
        car_parts_color_set(index, 0x8011AE58u);
    }
}

PPRet pp_thunk_car_model_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_build((s16)a[0].v.i, (s16)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_build = { "car_model_build", 0x800B15B4u, "iii", 'v', 32, pp_thunk_car_model_build, 'g' };
