/*
 * fe10_carsetup — set-up of the car-select screen.
 *
 * fe_car_setup runs from the screen handler while the set-up flag (car_select_ready) is 0. It starts with the ghost-list helper and requests the screen's resources (resource ids 0x3E, then 0x50 and 0x3D in
 * attract mode, otherwise a venue-dependent set), builds each player's records, option lists and models and the UI element boxes, and sets the cursors and default values from the player count (num_humans)
 * and the language byte (lang).
 *
 * ROM: 0x803A0FD8 (3796 bytes)  fe_car_setup
 *
 * Native: a player's screen state is the car_select_* arrays (cursor row, top row, input armed, confirmed, part sound, the car and its list index, the 13-car list with its count, the list entries with
 * their highlight / heading / offset / car), the option tables are car_trans / car_engine / car_tire / car_frame / car_colour (13 defaults, then the current option of each car for each player in `current`),
 * car_param_idx, car_tex_index, arr_80111648, arr_8011168C and the wheel scale tables (the same 13 + 52 layout), the two arrow models of a player are car_select_arrow_nodes with the scene nodes the
 * transforms of car_name_boards carry. The profile of a player is players[p].handle_48. The screen's 38 blits are car_select_blits (NewMultiBlit's descriptors); the 48 transforms it allocates are kept
 * as handles in the table of transform owners (owner_table_set). The callees take typed pointers (their own ports); the player of fe_car_rows_setup is its argument (the original reads the byte of its caller's frame).
 *
 * dc-direct: 0x803A0498=frontend/fe10_carfns1.c, 0x8039D300=frontend/fe10_carfns1.c, 0x8039E3BC=frontend/fe10_carfns1.c, 0x8039FF04=frontend/fe10_carfns1.c, 0x800A7D6C=render/xform_alloc.c, 0x800C9BE0=modes/init_state_begin.c, 0x800A5A40=camera/viewport_fullscreen_set.c, 0x800A6404=render/split_views_setup_2p_full_width.c, 0x800BB140=cars/car_slots_shuffle_load.c, 0x800B2928=audio/car_model_tables_init.c, 0x800B8374=objects/view_frame_quads_create.c, 0x800B3B4C=frontend/ui_box_create.c, 0x8008D6B0=math/mat3_copy.c, 0x80092E2C=frontend/res_record_find_by_name.c, 0x8008E398=math/sign_extend_call.c, 0x8008AE8C=render/scene_node_hide.c, 0x8008B0D8=render/scene_node_show.c, 0x800F7620=unlocks/unl_car_unlocked.c, 0x800F75EC=unlocks/unl_trans_unlocked.c, 0x800F7604=unlocks/unl_engine_unlocked.c, 0x800F75D0=unlocks/unl_tire_unlocked.c, 0x800F75B0=unlocks/unl_frame_unlocked.c, 0x800CDA60=save/profile_car_part_get.c, 0x800C7578=save/profile_car_part_set.c, 0x800CDE88=save/profile_car_get.c, 0x800CCA04=save/profile_car_set.c, 0x800CDDE8=save/profile_colour_get.c, 0x800B37E8=hud/NewMultiBlit.c, 0x800B82C8=objects/view_records_reset_all.c, 0x800B811C=objects/view_records_update.c, 0x800B6138=objects/controller_and_player_input_clear.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/profile_types.h"
#include "rom_calls.h"

/* the native functions of these names are called directly (rom_calls.h: the registry call macros of the same functions) */
#undef xform_alloc
#undef init_state_begin
#undef viewport_fullscreen_set
#undef split_views_setup_2p_full_width
#undef car_slots_shuffle_load
#undef car_model_tables_init
#undef view_frame_quads_create
#undef ui_box_create
#undef mat3_copy
#undef res_record_find_by_name
#undef sign_extend_call
#undef scene_node_hide
#undef scene_node_show
#undef NewMultiBlit
#undef view_records_reset_all
#undef view_records_update
#undef controller_and_player_input_clear
#undef profile_car_part_get
#undef profile_car_part_set
#undef profile_car_get
#undef profile_car_set
#undef profile_colour_get
#undef unl_car_unlocked
#undef unl_trans_unlocked

/* callee ports: the native functions of their files, called directly */
Xform *pp_xform_alloc(void);
void pp_init_state_begin(const ProfileOwner *owner);
void viewport_fullscreen_set(void);
s32 split_views_setup_2p_full_width(s32 count);
void pp_car_slots_shuffle_load(s32 force);
void pp_car_model_tables_init(s32 for_game);
void pp_view_frame_quads_create(void);
arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void mat3_copy(const f32 *src, f32 *dst);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);
void pp_view_records_reset_all(void);
void pp_view_records_update(void);
void controller_and_player_input_clear(void);
s8 pp_profile_car_part_get(const ProfileOwner *owner, u8 car, u8 option);
void pp_profile_car_part_set(ProfileRef *obj, u8 index, u8 field, s8 value);
u8 pp_profile_car_get(const ProfileOwner *owner);
void pp_profile_car_set(ProfileRef *handle, u8 value);
u8 pp_profile_colour_get(const ProfileOwner *owner);
s8 pp_unl_car_unlocked(s32 row, s32 col);
s8 pp_unl_trans_unlocked(s32 row, s32 column);
s8 pp_unl_engine_unlocked(s32 row, s32 column);
s8 pp_unl_tire_unlocked(s32 row, s32 column);
s8 pp_unl_frame_unlocked(s32 row, s32 col);
/* the other functions of the car-select overlay (fe10_carfns1.c) */
void fe_car_ghosts(void);
void fe_car_stat_factors(s32 p);
void fe_car_rows_build(s32 p);
void fe_car_rows_setup(s32 player);

#define CARS 13                 /* the cars of a player's list; an option table holds 13 defaults, then 13 entries a player */
#define OPTION_CURRENT 13       /* the chosen values follow the 13 defaults */
#define OPTION_MODEL_ROW 136    /* the model-type option's table inside car_tex_index */
#define OPTION_SOUND_ROW 68     /* the sound option's table inside car_tex_index */
#define LIST_ENTRY_STRIDE 13    /* car_select_entries: 13 entries a player */
#define ARROW_NAME_SIZE 12      /* the arrow model record names of car_select_arrow_names are 12 bytes apart */
#define BOXES 4
#define XFORMS 48
#define BLITS 38

/* the unit matrix every transform of the screen starts from */
static const f32 identity_matrix[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

static const ProfileOwner *profile_owner(const PlayerRec *rec)
{
    return (const ProfileOwner *)rec->handle_48;
}

static ProfileRef *profile_ref(const PlayerRec *rec)
{
    return (ProfileRef *)rec->handle_48;
}

/* the saved option `option` of car c in the profile of the player */
static s8 profile_option(const PlayerRec *rec, s32 c, s32 option)
{
    return pp_profile_car_part_get(profile_owner(rec), (u8)(c & 0xFF), (u8)option);
}

/* the option byte at *slot, while the unlock test (player, value) says 0: value - 1, at -1 -> 0 and stop */
static void unlock_fix(s8 (*unlocked)(s32 row, s32 column), s32 p, s8 *slot)
{
    s32 v;

    if (unlocked(p, (s32)*slot) != 0)
        return;
    for (;;) {
        *slot = (s8)(*slot - 1);
        v = *slot;
        if (v < 0) {
            *slot = 0;
            return;
        }
        if (unlocked(p, v) != 0)
            return;
    }
}

/* entry `index` of the table of transform handles the models are placed with (4 rows of 12): the model keeps column 0 of each row in arr_803B9AA0 and columns 1 to 11 in the arrays of
 * unk_803B9A8E that overlap the table (as scene_node_create_owned reads them); a handle is the transform's address word */
static void owner_table_set(s32 index, u32 handle)
{
    s32 r = nat_index(index, XFORMS, __LINE__) / 12;
    s32 c = index % 12;

    if (c == 0) {
        arr_803B9AA0[r].unk_0 = handle;
        return;
    }
    switch (r) {
    case 0: unk_803B9A8E.unk_16[c - 1] = (s32)handle; break;
    case 1: unk_803B9A8E.unk_46[c - 1] = (s32)handle; break;
    case 2: unk_803B9A8E.unk_76[c - 1] = (s32)handle; break;
    default: unk_803B9A8E.unk_A6[c - 1] = (s32)handle; break;
    }
}

static u32 req(u32 id)
{
    return res_request(id, 0, 0, 0, 0);
}

void fe_car_setup(void)
{
    s32 n;
    s32 p;
    s32 i;

    fe_car_ghosts();
    req(0x3E);
    if (unk_80156994 != 0) {
        req(0x50);
        req(0x3D);
    } else if (track_index >= 6) {
        req(0x50);
    } else {
        req(0x51);
    }

    n = num_humans;
    car_select_all_confirmed = 0;
    if (n > 0) {
        p = 0;
        do {
            NAT_AT(car_select_cursor_row, p) = 0;
            NAT_AT(car_select_input_armed, p) = 1;
            NAT_AT(car_select_top_row, p) = 1;
            NAT_AT(car_select_confirmed, p) = 0;
            NAT_AT(car_select_part_sound, p) = -1;
            fe_car_stat_factors(p);
            n = num_humans;
            p++;
        } while (p < n);
    }
    if (n > 0) {
        /* the car-order list of each player: the 13 cars of car_select_order */
        p = 0;
        do {
            s32 j;

            NAT_AT(car_select_count, p) = 0;
            for (j = 0; j != CARS; j++) {
                s32 v = NAT_AT(car_select_count, p);

                NAT_AT(car_select_list, CARS * p + v) = car_select_order[j];
                NAT_AT(car_select_count, p) = (s16)(v + 1);
            }
            p++;
        } while (p < n);
    }
    for (i = 0; i < XFORMS; i++)
        owner_table_set(i, nat_map_n64(pp_xform_alloc()));
    pp_init_state_begin(unk_801543D4 < 4 ? (const ProfileOwner *)NAT_AT(players, unk_801543D4).handle_48 : NULL);
    padkind[0] = 0;
    unk_80146181 = 0;
    unk_80146182 = 0;
    unk_80146183 = 0;
    for (i = 0; i < 6; i++)
        game_car[i].nav_seg_len = 90.0f;
    viewport_fullscreen_set();
    nplayers = num_humans;
    if (nplayers == 3)
        nplayers = 4;
    if (game_mode == 2) {
        car_select_slot_last = 3;
        nplayers = 4;
        if (unk_80156994 == 0) {
            car_select_slot_last = 1;
            nplayers = 2;
        }
    }
    split_views_setup_2p_full_width((s32)nplayers);
    {
        /* the camera values: one view / more views */
        const f32 *view = nplayers == 1 ? &car_select_view_params[0] : &car_select_view_params[3];

        car_select_view_scale = 1.0f;
        car_select_row_layout[0] = view[0];
        car_select_row_layout[1] = 40.0f;
        car_select_row_layout[2] = 0.0f;
        car_select_row_layout[3] = view[1];
        car_select_row_layout[4] = view[2];
        car_select_row_layout[5] = 15.0f;
        car_select_row_layout[6] = 11.25f;
    }
    pp_car_slots_shuffle_load(1);
    pp_car_model_tables_init(1);
    pp_view_frame_quads_create();
    for (i = 0; i < BOXES; i++)
        car_select_boxes[i].box = pp_ui_box_create(-20, 0, -10, 10, 0xC0, 0, 0, 0);

    if (num_humans > 0) {
        p = 0;
        do {
            PlayerRec *rec = &players[p];
            NameBoard *board = &car_name_boards[p];
            s8 *trans = &car_trans.current[CARS * p];
            s8 *engine = &car_engine.current[CARS * p];
            s8 *tire = &car_tire.current[CARS * p];
            s8 *frame = &car_frame.current[CARS * p];
            s8 *param = &car_param_idx.v[OPTION_CURRENT + CARS * p];
            s8 *model_row = &car_tex_index[OPTION_MODEL_ROW + OPTION_CURRENT + CARS * p];
            s8 *tune = &arr_80111648[OPTION_CURRENT + CARS * p];
            s8 *variant = &arr_8011168C[OPTION_CURRENT + CARS * p];
            s8 *part8 = &car_tex_index[OPTION_CURRENT + CARS * p];
            s8 *sound_row = &car_tex_index[OPTION_SOUND_ROW + OPTION_CURRENT + CARS * p];
            f32 *wheel_front = &wheel_scale_front[OPTION_CURRENT + CARS * p];
            f32 *wheel_rear = &wheel_scale_rear[OPTION_CURRENT + CARS * p];
            s32 handle;
            f32 heading;
            s32 c;

            mat3_copy(identity_matrix, board->board[0].m);
            mat3_copy(identity_matrix, board->board[1].m);
            /* the two arrow models: pp_sign_extend_call is scene_node_create with a 16-bit index */
            handle = pp_res_record_find_by_name(&car_select_arrow_names[0], 0, (s8)(lang.unk_0_0 - 1), 1);
            handle = pp_sign_extend_call((u32)handle, nat_map_n64(&board->board[0]), -1, 0x40000u);
            NAT_AT(car_select_arrow_nodes, p).node[0] = handle;
            handle = pp_res_record_find_by_name(&car_select_arrow_names[ARROW_NAME_SIZE], 0, (s8)(lang.unk_0_0 - 1), 1);
            handle = pp_sign_extend_call((u32)handle, nat_map_n64(&board->board[1]), -1, 0);
            NAT_AT(car_select_arrow_nodes, p).node[1] = handle;
            scene_node_hide(car_select_arrow_nodes[p].node[0], 1, 15);
            scene_node_hide(car_select_arrow_nodes[p].node[1], 1, 15);
            if (game_mode == 2) {
                scene_node_show(car_select_arrow_nodes[p].node[0], 0, 15);
                scene_node_show(car_select_arrow_nodes[p].node[1], 0, 15);
            } else {
                u32 mask = 1u << ((u32)p & 31);

                scene_node_show(car_select_arrow_nodes[p].node[0], 0, mask);
                scene_node_show(car_select_arrow_nodes[p].node[1], 0, mask);
            }
            board->board[0].pos_y = 2.0f;
            board->board[1].pos_y = 2.0f;
            board->board[0].pos_z = 15.0f;
            board->board[1].pos_z = 15.0f;
            board->board[0].pos_x = 0.0f;
            board->board[1].pos_x = 0.0f;
            fe_car_rows_setup(p);
            heading = car_select_entry_heading;
            for (c = 0; c < CARS; c++) {
                trans[c] = (s8)profile_option(rec, c, 0);
                engine[c] = (s8)profile_option(rec, c, 1);
                unlock_fix(pp_unl_engine_unlocked, p, &engine[c]);
                pp_profile_car_part_set(profile_ref(rec), (u8)(c & 0xFF), 1, engine[c]);
                tire[c] = (s8)profile_option(rec, c, 2);
                unlock_fix(pp_unl_tire_unlocked, p, &tire[c]);
                pp_profile_car_part_set(profile_ref(rec), (u8)(c & 0xFF), 2, tire[c]);
                frame[c] = (s8)profile_option(rec, c, 3);
                unlock_fix(pp_unl_frame_unlocked, p, &frame[c]);
                pp_profile_car_part_set(profile_ref(rec), (u8)(c & 0xFF), 3, frame[c]);
                param[c] = (s8)profile_option(rec, c, 4);
                if (game_mode != 4 && param[c] >= 2)
                    param[c] = 1;
                model_row[c] = (s8)profile_option(rec, c, 5);
                tune[c] = (s8)profile_option(rec, c, 6);
                variant[c] = (s8)profile_option(rec, c, 7);
                part8[c] = (s8)profile_option(rec, c, 8);
                sound_row[c] = (s8)profile_option(rec, c, 9);
                wheel_front[c] = (f32)(s32)profile_option(rec, c, 10) / 100.0f + 0.75f;
                wheel_rear[c] = (f32)(s32)profile_option(rec, c, 11) / 100.0f + 0.75f;
                if (unk_801407D0 == 0) {
                    wheel_front[c] = wheel_scale_front[c];
                    wheel_rear[c] = wheel_scale_rear[c];
                }
            }
            /* the player's car: stepped down (0 -> 12) until it is unlocked */
            car_select_car[p] = (s8)pp_profile_car_get(profile_owner(rec));
            if (pp_unl_car_unlocked(p, (s32)car_select_car[p]) == 0) {
                do {
                    s32 v = car_select_car[p];

                    if (v != 0)
                        car_select_car[p] = (s8)(v - 1);
                    else
                        car_select_car[p] = 12;
                } while (pp_unl_car_unlocked(p, (s32)car_select_car[p]) == 0);
            }
            /* its index in the car-order list */
            {
                s32 index;
                s32 count;

                car_select_list_index[p] = 0;
                index = car_select_list_index[p];
                count = NAT_AT(car_select_count, p);
                if (index < count) {
                    s32 car = car_select_car[p];

                    while (car != NAT_AT(car_select_list, CARS * p + index)) {
                        car_select_list_index[p] = (s8)(index + 1);
                        index = car_select_list_index[p];
                        if (index >= count)
                            break;
                    }
                }
                if (index >= count) {
                    car_select_list_index[p] = (s8)(p + 1);
                    car_select_car[p] = NAT_AT(car_select_list, CARS * p + (s32)car_select_list_index[p]);
                    pp_profile_car_set(profile_ref(rec), (u8)car_select_car[p]);
                }
            }
            car_select_slot_car[p] = -1;
            fe_car_rows_build(p);
            {
                s32 count = NAT_AT(car_select_count, p);

                if (count > 0) {
                    s32 distance = -car_select_list_index[p];
                    s32 k = 0;

                    do {
                        s32 a2;

                        CarSelectEntry *entry = &NAT_AT(car_select_entries, LIST_ENTRY_STRIDE * p + k);

                        entry->offset = (s8)distance;
                        a2 = entry->offset;
                        k++;
                        if (a2 < 0)
                            entry->offset = (s8)(a2 + count);
                        distance++;
                        entry->car = (s8)(NAT_AT(car_select_list, CARS * p + k - 1) + CARS * p);
                        entry->heading = heading;
                    } while (k < count);
                }
            }
            if (game_mode == 6) {
                rec->active = 6;
            } else {
                u32 colour = pp_profile_colour_get(profile_owner(rec));

                rec->active = (u8)colour;
                if (pp_unl_trans_unlocked(p, (s32)(colour & 0xFFu)) == 0) {
                    for (;;) {
                        u32 t = (u32)rec->active - 2u;

                        rec->active = (u8)t;
                        /* (a value & 0xFF is never negative: the ROM's +2 fix-up arm is dead code) */
                        if (pp_unl_trans_unlocked(p, (s32)(t & 0xFFu)) != 0)
                            break;
                    }
                }
            }
            for (c = 0; c < CARS; c++)
                car_colour.current[CARS * p + c] = (s8)rec->active;
            p++;
        } while (p < num_humans);
    }
    car_select_blit = pp_NewMultiBlit(0, 0, &car_select_blits[0], BLITS);
    pp_view_records_reset_all();
    pp_view_records_update();
    controller_and_player_input_clear();
    car_select_ready = 1;
}
