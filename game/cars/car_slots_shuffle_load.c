/*
 * car_slots_shuffle_load — chooses and loads the car models for the 13
 * race slots.
 *
 * With force non-zero, only calls fe_car_slots_reset (overlay ROM
 * overlay) and returns. Otherwise walks the 13 slots (slots[], the
 * model ids loaded for them in car_model_slot[]). For a slot below 6
 * with debug_flags bit 3 set or vehicle mode 1, it picks a random car model
 * (LCG on the game seed) that no earlier slot has, copies the type, tune
 * and variant from the model tables, and loads the model resource (88 +
 * model, res_slot_find / res_request) if enough memory is free (heap_free_bytes
 * against the archive size + 512), trying following models
 * otherwise and, if none fits, reusing one already chosen. For slots
 * below 6 in vehicle mode 2 it loads the slot's own model in the same way.
 * Each loaded slot is set up with car_model_slot_init; every other slot
 * copies the first slot's model and handle.
 *
 * Native: the slot table is slots[] (SlotStatus: model, car_type, tune, variant), the three byte tables of the model are car_tex_index (the
 * model type, row 136), car_tune_idx and car_variant_idx, the size of a model's archive is res_size_table[88 + model]. The original's gotos are the
 * three exits of the search for room (a model that fits, a model reused from an earlier slot).
 *
 * ROM: 0x800BB140 (1372 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, void *arena);   /* boot/boot_spine.c: res_request */
void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data);
s32 pp_res_slot_find(s32 arg0, s8 arg1);
u32 pp_heap_free_bytes(u32 heap);

extern void fe_car_slots_reset(void);   /* frontend/fe_car_slots_reset.c */

void pp_car_slots_shuffle_load(s32 force);

#define CAR_MODEL_TYPE_ROW 136      /* the car model type of a car is car_tex_index[136 + model] (profile_car_parts_default_set.c) */

/* the next value of the game's random generator (bits 16 to 30), as the original's inlined copy of rand */
static s32 next_rand(void)
{
    seed.state = (s32)((u32)seed.state * 1103515245u + 12345u);
    return (seed.state >> 16) & 32767;
}

/* the bytes the model's archive needs, with the margin the original keeps free */
static u32 model_need(u32 model)
{
    return (u32)NAT_AT(res_size_table, 88 + (s32)model).size + 512u;
}

static void load_model(s32 slot, SlotStatus *sel, s32 *loaded)
{
    car_model_slot[slot] = (s16)bsp_resource_request((u32)(sel->model + 88), 1, 0, 0, 0);
    (*loaded)++;
}

void pp_car_slots_shuffle_load(s32 force)
{
    s32 i;
    s32 scan;
    s32 loaded;
    s32 choice;
    u32 available;
    f32 range;
    SlotStatus *sel;
    s32 fits;

    if (force) {
        fe_car_slots_reset();
        return;
    }
    loaded = 0;
    for (i = 0; i < 13; i++) {
        sel = &NAT_AT(slots, i);
        if (i < 6 && ((gstate & 8) || NAT_AT(cars, i).kind == 1)) {
            do {
                sel->model = (u8)(u32)(((f32)next_rand() * 13.0f) / 32768.0f);
                for (scan = 0; scan < i; scan++)
                    if (sel->model == slots[scan].model)
                        break;
            } while (scan != i);
            sel->car_type = (u8)NAT_AT(car_tex_index, CAR_MODEL_TYPE_ROW + sel->model);
            sel->tune_3_ = (u8)NAT_AT(car_tune_idx, sel->model);
            sel->variant_4_ = (u8)NAT_AT(car_variant_idx, sel->model);
            available = pp_heap_free_bytes(0);
            scan = 0;
            fits = !(available < model_need(sel->model));
            if (!fits) {
                /* the following models whose resource is not loaded and fits */
                do {
                    if (pp_res_slot_find(sel->model + 88, -1) < 0) {
                        available = pp_heap_free_bytes(0);
                        if (available >= model_need(sel->model)) {
                            fits = 1;
                            break;
                        }
                    }
                    scan++;
                    sel->model = (u8)(((s32)sel->model + 1) % 13);
                } while (scan < 13);
                if (!fits) {
                    /* any following model that fits */
                    scan = 0;
                    do {
                        available = pp_heap_free_bytes(0);
                        scan++;
                        if (available >= model_need(sel->model)) {
                            fits = 1;
                            break;
                        }
                        sel->model = (u8)(((s32)sel->model + 1) % 13);
                    } while (scan != 13);
                }
                if (!fits) {
                    /* nothing fits: reuse the model of an earlier slot */
                    range = (f32)loaded;
                    do {
                        choice = (s32)(((f32)next_rand() * range) / 32768.0f);
                    } while (num_humans < loaded && NAT_AT(slots, choice).model >= 13);
                    sel->model = NAT_AT(slots, choice).model;
                    car_model_slot[i] = NAT_AT(car_model_slot, choice);
                    car_model_slot_init(i, (s32)sel->model, 0);
                    continue;
                }
            }
            load_model(i, sel, &loaded);
            car_model_slot_init(i, (s32)sel->model, 0);
            continue;
        }
        if (i < 6 && NAT_AT(cars, i).kind == 2) {
            available = pp_heap_free_bytes(0);
            if (available < model_need(sel->model)) {
                for (sel->model = 0; sel->model < 13; sel->model = (u8)(sel->model + 1)) {
                    available = pp_heap_free_bytes(0);
                    if (available >= model_need(sel->model))
                        break;
                }
                if (sel->model >= 13) {
                    sel->model = slots[0].model;
                    car_model_slot[i] = car_model_slot[0];
                    car_model_slot_init(i, (s32)sel->model, 0);
                    continue;
                }
            }
            load_model(i, sel, &loaded);
            car_model_slot_init(i, (s32)sel->model, 0);
        } else {
            sel->model = slots[0].model;
            car_model_slot[i] = car_model_slot[0];
        }
    }
}

PPRet pp_thunk_car_slots_shuffle_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_slots_shuffle_load((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_slots_shuffle_load = { "car_slots_shuffle_load", 0x800BB140u, "i", 'v', 32, pp_thunk_car_slots_shuffle_load, 'g' };
