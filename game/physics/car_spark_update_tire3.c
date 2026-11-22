/*
 * car_spark_update_tire3 — updates the fifth car effect slot from the speed and a car flag.
 *
 * Slot callback installed by car_part_slots_init, called with the slot and an enable
 * halfword. The effect is flagged on when speed is at least 21 and bit 0x2000 of the record flags (+232) is set. It then calls car_spark_update (a static copy is in this
 * file) with effect id 194, at record +212 minus the constant at 0x80123898 (k_spark.tire3_x_offset), y = record +216 plus twice the value at car+1348, z = record +220. The shared flicker animation and the
 * helper copies are described in car_spark_update.c.
 *
 * ROM: 0x8008BC94 (264 bytes)
 * dc-vary: 8014A640=41A80000; 8014AE48=41A80000; 8014B650=41A80000; 8014BE58=41A80000; 8014C660=41A80000; 8014CE68=41A80000
 * Native: the slot is a CarSlot of the car's table (state, handle = the scene node, index = the car), the car a CarData of game_car[] and its
 * physics record a Car of cars[]; the effect node's transform is an Xform (the node's object word, mapped by the address map). The scene
 * node calls, LookInDir and mat3_scale are called directly on the node's own Xform; model_part_set stays a registry call (its record list is read at an N64 address). The unconverted code
 * returns from the update with the node shown and the frame set, or hides the node and sets state -1 (the label `reload`): the structured
 * form carries that as the fall-through after the if.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "render/car_native.h"
#include "rom_calls.h"
#undef scene_node_show   /* the converted functions, called directly */
#undef scene_node_hide
#undef LookInDir
#undef mat3_scale

void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_hide(s32 node, s32 mode, u32 views);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);

static s32 pp_visual_show_set(s32 flag, const CarSlot *slot);
static s32 pp_rand(void);
static f32 pp_Random(f32 max);
static Xform *pp_model_mat(s16 idx);
static void pp_scene_node_orient_place(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz);
static void pp_spark_place(CarSlot *slot, const CarData *car, f32 nx, f32 ny, f32 nz);
static void pp_car_spark_update(CarSlot *slot, s32 flag, s32 id, f32 nx, f32 ny, f32 nz, s16 enable);
void pp_car_spark_update_tire3(CarSlot *slot, s16 enable);

/* shows (flag set) or hides the slot's scene node for the four player views; returns flag */
static s32 pp_visual_show_set(s32 flag, const CarSlot *slot)
{
    if (flag) {
        scene_node_show(slot->handle, 0, 15);
    } else {
        scene_node_hide(slot->handle, 1, 15);
    }
    return flag;
}

static s32 pp_rand(void)
{
    seed.unk_0_0 = (s32)((u32)seed.unk_0_0 * 1103515245u + 12345u);
    return (seed.unk_0_0 >> 16) & 32767;
}

static f32 pp_Random(f32 max)
{
    f32 rannum;

    rannum = ((f32)(pp_rand() & 32767) * max) / 32768.0f;
    return rannum;
}

/* the transform record of a scene node: its object word, a 3x3 matrix followed by the position */
static Xform *pp_model_mat(s16 idx)
{
    return NAT_AT(models, idx).obj;
}

/* puts the node at (x, y, z) as a direction for LookInDir (which reads it at the position words and writes the matrix), then sets the position (nx, ny, nz) */
static void pp_scene_node_orient_place(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz)
{
    Xform *v;

    v = pp_model_mat((s16)idx);
    v->pos_x = x;
    v->pos_y = y;
    v->pos_z = z;
    LookInDir(&v->pos_x, (f32 (*)[3])v->m);
    v->pos_x = nx;
    v->pos_y = ny;
    v->pos_z = nz;
}

/* orients the slot's node along the car's V_A4 vector, moves it to (nx, ny, nz) and scales the matrix down below speed 100 */
static void pp_spark_place(CarSlot *slot, const CarData *car, f32 nx, f32 ny, f32 nz)
{
    s16 t;
    Xform *m;

    pp_scene_node_orient_place(slot->handle, car->V_A4[0], car->V_A4[1], car->V_A4[2], nx, ny, nz);
    t = (s16)pp_f2i_s32(cars[nat_idx(slot->index, 6)].magvel_3F0);
    if (t < 100) {
        m = pp_model_mat(slot->handle);
        mat3_scale((const f32 (*)[3])m->m, (f32 (*)[3])m->m, (f32)t / 1.0e2f);
    }
}

static void pp_car_spark_update(CarSlot *slot, s32 flag, s32 id, f32 nx, f32 ny, f32 nz, s16 enable)
{
    const CarData *car;
    s32 hide;

    car = &game_car[nat_idx(slot->index, 6)];
    hide = 1;
    if (enable != 0 && !(gstate & 8)) {
        hide = 0;
        if (slot->state < 0) {
            if (flag == 0) {
                hide = 1;
            } else {
                slot->state = 0;
                pp_spark_place(slot, car, nx, ny, nz);
            }
        } else if (flag != 0) {
            pp_spark_place(slot, car, nx, ny, nz);
            slot->state = (s16)(slot->state + 1);
            if (slot->state >= 3) {
                slot->state = pp_f2i_s16(pp_Random(4.0f) + 2.0f);
            }
        } else if (slot->state >= 4) {
            slot->state = 3;
        } else {
            slot->state = (s16)(slot->state - 1);
        }
        if (!hide) {
            if (slot->state >= 6) {
                slot->state = 5;
            }
            if (pp_visual_show_set(slot->state >= 0, slot) != 0) {
                model_part_set((s32)NAT_AT(texframes, id).tex_id_0, 0, (s32)NAT_AT(arr_80161368, slot->state));
                return;
            }
        }
    }
    scene_node_hide(slot->handle, 1, 15);
    slot->state = -1;
}

void pp_car_spark_update_tire3(CarSlot *slot, s16 enable)
{
    f32 two = 2.0f;
    const CarData *car;
    const Car *rec;
    s32 flag;
    s16 lvl;

    car = &game_car[nat_idx(slot->index, 6)];
    rec = &cars[nat_idx(slot->index, 6)];
    lvl = (s16)pp_f2i_s32(rec->magvel_3F0);
    flag = lvl >= 21 && (car->flags_E8 & 8192) != 0;
    pp_car_spark_update(slot, flag, 194, car->TIRER_3_TIRER[0] - k_spark.tire3_x_offset, car->TIRER_3_TIRER[1] + rec->tire3_tradius * two, car->TIRER_3_TIRER[2], enable);
}

PPRet pp_thunk_car_spark_update_tire3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_spark_update_tire3(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_spark_update_tire3 = { "car_spark_update_tire3", 0x8008BC94u, "ii", 'v', 32, pp_thunk_car_spark_update_tire3, 'g' };
