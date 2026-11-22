/*
 * car_spark_bottom_update — updates the first car effect slot from the speed and a car flag.
 *
 * Slot callback installed by car_part_slots_init, called with the slot and an enable
 * halfword. The effect is flagged on when speed (car+0x3F0) is at least 13 and either car+1601 is nonzero or bit 0x800 of the record flags (+232) is set. It then calls car_spark_update (a static copy is in this
 * file) with effect id 194, at x 0, y = record +216 plus 2 (or the wheel-3 value at car+1348 when car+1601 is zero), z = record +220 minus 2. The shared flicker animation and the
 * helper copies are described in car_spark_update.c.
 *
 * ROM: 0x8008B964 (288 bytes)
 *
 * Native: the slot is a CarSlot, the car record a CarData (flags, tire-3 position), the car state a Car (speed, scrape byte, wheel-3 radius);
 * the file-local copy of car_spark_update is the one of car_spark_update.c.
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

#undef car_spark_bottom_update /* rom_calls.h: the registry call macro of this function */

static void pp_car_spark_update(CarSlot *slot, s32 on, s32 id, f32 dx, f32 dy, f32 dz, s16 update);
void pp_car_spark_bottom_update(CarSlot *slot, s16 enable);

/* visual_show_set: shows (flag set) or hides the slot's model node; returns the flag */
static s32 spark_show_set(s32 flag, const CarSlot *slot)
{
    if (flag)
        scene_node_show(slot->handle, 0, 15);
    else
        scene_node_hide(slot->handle, 1, 15);
    return flag;
}

/* rand: steps the shared generator, 15 bits from bit 16 */
static s32 rand_step(void)
{
    seed.unk_0_0 = (s32)((u32)seed.unk_0_0 * 1103515245u + 12345u);
    return (seed.unk_0_0 >> 16) & 32767;
}

/* Random: a float in [0, max) */
static f32 random_f32(f32 max)
{
    f32 rannum;

    rannum = ((f32)(rand_step() & 32767) * max) / 32768.0f;
    return rannum;
}

/* the transform of a scene node */
static Xform *model_mat(s16 node)
{
    return models[nat_idx(node, 600)].obj;
}

/* scene_node_orient_place: the position slot holds (x, y, z) while LookInDir builds the matrix from it, then it takes (nx, ny, nz) */
static void node_orient_place(s32 node, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz)
{
    Xform *v;

    v = model_mat((s16)node);
    v->pos_x = x;
    v->pos_y = y;
    v->pos_z = z;
    LookInDir(&v->pos_x, (f32 (*)[3])v->m);
    v->pos_x = nx;
    v->pos_y = ny;
    v->pos_z = nz;
}

/* places the model at the car's position along (dx, dy, dz) and scales it by speed / 100 below a speed of 100 */
static void spark_place(const CarSlot *slot, f32 dx, f32 dy, f32 dz)
{
    s32 car = (s32)nat_idx(slot->index, 6);
    s16 t;
    Xform *m;

    node_orient_place(slot->handle, game_car[car].V_A4[0], game_car[car].V_A4[1], game_car[car].V_A4[2], dx, dy, dz);
    t = (s16)pp_f2i_s32(cars[car].magvel_3F0);
    if (t < 100) {
        m = model_mat(slot->handle);
        mat3_scale((const f32 (*)[3])m->m, (f32 (*)[3])m->m, (f32)t / 1.0e2f);
    }
}

static void pp_car_spark_update(CarSlot *slot, s32 on, s32 id, f32 dx, f32 dy, f32 dz, s16 update)
{
    if (update != 0 && !(gstate & 8) && !(slot->state < 0 && on == 0)) {
        if (slot->state < 0) {
            slot->state = 0;
            spark_place(slot, dx, dy, dz);
        } else if (on != 0) {
            spark_place(slot, dx, dy, dz);
            slot->state = (s16)(slot->state + 1);
            if (slot->state >= 3)
                slot->state = pp_f2i_s16(random_f32(4.0f) + 2.0f);
        } else if (slot->state >= 4) {
            slot->state = 3;
        } else {
            slot->state = (s16)(slot->state - 1);
        }
        if (slot->state >= 6)
            slot->state = 5;
        if (spark_show_set(slot->state >= 0, slot) != 0) {
            model_part_set((s32)texframes[nat_idx(id, 386)].tex_id_0, 0, (s32)arr_80161368[nat_idx(slot->state, 10)]);
            return;
        }
    }
    scene_node_hide(slot->handle, 1, 15);
    slot->state = -1;
}


void pp_car_spark_bottom_update(CarSlot *slot, s16 enable)
{
    s32 car = (s32)nat_idx(slot->index, 6);
    s16 lvl;
    s32 t;

    lvl = (s16)pp_f2i_s32(cars[car].magvel_3F0);
    t = cars[car].topscrape_641_;
    pp_car_spark_update(slot, lvl >= 13 && (t != 0 || (game_car[car].flags_E8 & 2048) != 0), 194, 0.0f,
                        game_car[car].TIRER_3_TIRER[1] + (t != 0 ? 2.0f : cars[car].tire3_tradius), game_car[car].TIRER_3_TIRER[2] - 2.0f, enable);
}

PPRet pp_thunk_car_spark_bottom_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_spark_bottom_update(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_spark_bottom_update = { "car_spark_bottom_update", 0x8008B964u, "ii", 'v', 32, pp_thunk_car_spark_bottom_update, 'g' };
