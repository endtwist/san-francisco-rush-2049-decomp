/*
 * car_spark_update — updates one car-attached flicker effect model (shared by b to f).
 *
 * Takes the effect slot (state s16 at +4, model node at +6, player at +8), an enable
 * flag, an effect id (index into the u16 table at 0x801427C0), a position and a
 * direction. When enabled and bit 8 of the word at 0x801174B4 is clear: from the
 * hidden state (-1) with the flag set the state becomes 0 and the model is placed
 * at the car's record position (0x80152818+player*952, +164..172) with the given
 * direction, scaled by speed/100 when the car's speed (car+0x3F0) is below 100;
 * while shown with the flag set it is placed again and the state steps up, jumping to
 * a random 2 to 5 when it reaches 3; with the flag clear it counts down (4 or more
 * drops to 3). The state is capped at 5. State 0 or more shows the model and sets its
 * texture from the u16 table at 0x80161368[state]; otherwise (or when disabled) the
 * model is hidden and the state is -1.
 * The file also carries file-local copies of visual_show_set, rand, Random,
 * model_mat and scene_node_orient_place (0x8008B640).
 *
 * ROM: 0x8008B69C (712 bytes)
 *
 * Native: the slot is a CarSlot (state, handle = scene node, index = car), the car record a CarData, the node's transform an Xform;
 * the node calls, the orientation (LookInDir), the scaling (mat3_scale) and the texture set stay registry calls on the transform's
 * address. The random generator is the shared seed word. The original reaches the hide at its end by a jump from two places; here
 * the same two conditions guard the body, and a state below 0 after the body falls through to the hide (which ran twice there too:
 * once in visual_show_set, once at the end).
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

#undef car_spark_update /* rom_calls.h: the registry call macro of this function */

void pp_car_spark_update(CarSlot *slot, s32 on, s32 id, f32 dx, f32 dy, f32 dz, s16 update);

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

void pp_car_spark_update(CarSlot *slot, s32 on, s32 id, f32 dx, f32 dy, f32 dz, s16 update)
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

PPRet pp_thunk_car_spark_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_spark_update(car_slot_at(a[0].v.i), (s32)a[1].v.i, (s32)a[2].v.i, a[3].v.f, a[4].v.f, a[5].v.f, (s16)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_car_spark_update = { "car_spark_update", 0x8008B69Cu, "iiifffi", 'v', 32, pp_thunk_car_spark_update, 'g' };
