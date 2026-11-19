/*
 * init_road — places a car at its start position and resets its per-wheel road state.
 *
 * Takes the car. Copies the start orientation (car+1760) to the live orientation
 * (car+748), to the second copy at car+1952 and to the car's race record
 * (0x80152818 + slot*952 + 44); when the byte at 0x801427A1 is set it also
 * re-normalises the orientation. The world position (car+556) is the start
 * position (car+1748) plus the start offset (car+1796) rotated by the orientation;
 * it is copied to car+1940, car+1868 and the record's +8. For each of the four
 * wheels it then builds the world positions of the tire and body corners (rotated
 * corner offset plus the car position, with the body corner copied to its
 * "last" slot), zeroes suspension compression, tire compression, road boost and
 * sound flags, and sets the road code to 8 (airborne).
 *
 * Native: the car is a Car (members the trace named: the 3-vectors are runs of consecutive floats, checked below; "roadcode" at +1564 is the
 * model's sviscode u16 run and "sviscode" at +1548 its roadcode s32 members: the model took the names the other way round); the tire corners
 * are CarSpec.tire_pos_x / tire_pos_y / tire_positions (z); the callees (mat3_copy, car_orientation_renormalize, vec3_mul_mat3) are the
 * native functions, called directly in the end state; under the harness their registry calls are replayed and their effects applied (the
 * original's frame is 16 bytes: the rotated offset at +0).
 *
 * ROM: 0x800CF374 (656 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef init_road   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"

#define RUN(last, first, n) _Static_assert(offsetof(Car, last) - offsetof(Car, first) == ((n) - 1) * sizeof(f32), "Car." #first " is not " #n " consecutive floats")
RUN(UV_22_30C, UV_00_2EC, 9);
RUN(reckon_UV_22, reckon_UV_00, 9);
RUN(inituv_8, inituv_0, 9);
RUN(initpos_2, initpos_0, 3);
RUN(grid_pos_z, grid_pos_x, 3);
RUN(unk_754, unk_74C, 3);
RUN(BODYR_3_z_120, BODYR_0_x, 12);
RUN(TIRERWR_3_z_270, TIRERWR_0_x, 12);
RUN(BODYRWR_3_z, BODYRWR_0_x, 12);
RUN(lastBODYRWR_11, lastBODYRWR_0, 12);
_Static_assert(offsetof(Car, sviscode_3) - offsetof(Car, sviscode) == 3 * sizeof(u16), "Car.sviscode is not four consecutive halfwords");

void init_road(Car *m);
void (mat3_copy)(const f32 *src, f32 *dst);
void (car_orientation_renormalize)(Car *car);
void (vec3_mul_mat3)(const f32 *vec, f32 *out, const f32 *mat);

/* init_road @ 0x800CF374 */
void init_road(Car *m)
{
    s32 i;
    f32 vec[3];
    CarData *rec = &game_car[NAT_IDX(m->slot_7C6, 6)];
    f32 *const suscomp[4] = { &m->suscomp_0, &m->suscomp_1_5D0, &m->suscomp_2, &m->suscomp_3 };
    f32 *const tpcomp[4] = { &m->tpcomp_0, &m->tpcomp_1, &m->tpcomp_2, &m->tpcomp_3 };
    s32 *const sviscode[4] = { &m->roadcode_0_60C, &m->roadcode_1_610, &m->roadcode_2_614, &m->roadcode_3_618 };
    s16 *const roadboost[4] = { &m->roadboost, &m->roadboost_1, &m->roadboost_2, &m->roadboost_3 };
    s16 *const sound_flags[4] = { &m->sound_flags_0, &m->sound_flags_1, &m->sound_flags_2, &m->sound_flags_3 };
    u16 *const roadcode = (u16 *)&m->sviscode;
    f32 *const tirerwr = &m->TIRERWR_0_x;
    f32 *const bodyr = &m->BODYR_0_x;
    f32 *const bodyrwr = &m->BODYRWR_0_x;
    f32 *const lastbodyrwr = &m->lastBODYRWR_0;

    NAT_CALL(mat3_copy(nat_map_n64(&m->inituv_0), nat_map_n64(&m->UV_00_2EC)), (mat3_copy)(&m->inituv_0, &m->UV_00_2EC));
    if (cheats_801427A1.super_speed) {
        NAT_CALL(car_orientation_renormalize(nat_map_n64(m)), (car_orientation_renormalize)(m));
    }
    NAT_CALL(mat3_copy(nat_map_n64(&m->inituv_0), nat_map_n64(&m->reckon_UV_00)), (mat3_copy)(&m->inituv_0, &m->reckon_UV_00));
    NAT_CALL(mat3_copy(nat_map_n64(&m->inituv_0), nat_map_n64(rec->matrix)), (mat3_copy)(&m->inituv_0, rec->matrix));
    NAT_CALL(vec3_mul_mat3(nat_map_n64(&m->grid_pos_x), NAT_FRAME_ADDR(16, 0), nat_map_n64(&m->UV_00_2EC)),
             (vec3_mul_mat3)(&m->grid_pos_x, vec, &m->UV_00_2EC),
             nat_local_f32v(NAT_FRAME_ADDR(16, 0), vec, 3));
    m->RWR[0] = m->initpos_0 + vec[0];
    m->RWR[1] = m->initpos_1 + vec[1];
    m->RWR[2] = m->initpos_2 + vec[2];
    m->reckonRWR[0] = m->RWR[0];
    m->reckonRWR[1] = m->RWR[1];
    m->reckonRWR[2] = m->RWR[2];
    m->unk_74C = m->RWR[0];
    m->unk_750 = m->RWR[1];
    m->unk_754 = m->RWR[2];
    rec->pos[0] = m->RWR[0];
    rec->pos[1] = m->RWR[1];
    rec->pos[2] = m->RWR[2];
    for (i = 0; i < 4; i++) {
        f32 corner[3];

        corner[0] = m->tires->tire_pos_x[i];
        corner[1] = m->tires->tire_pos_y[i];
        corner[2] = m->tires->tire_positions[i];
        NAT_CALL(vec3_mul_mat3(nat_map_n64(&m->tires->tire_pos_x[i]), nat_map_n64(&tirerwr[i * 3]), nat_map_n64(&m->UV_00_2EC)),
                 (vec3_mul_mat3)(corner, &tirerwr[i * 3], &m->UV_00_2EC));
        tirerwr[i * 3 + 0] = tirerwr[i * 3 + 0] + m->RWR[0];
        tirerwr[i * 3 + 1] = tirerwr[i * 3 + 1] + m->RWR[1];
        tirerwr[i * 3 + 2] = tirerwr[i * 3 + 2] + m->RWR[2];
        *suscomp[i] = (f32)0;
        *tpcomp[i] = (f32)0;
        roadcode[i] = 8;
        *sviscode[i] = roadcode[i];
        *roadboost[i] = 0;
        *sound_flags[i] = 0;
        NAT_CALL(vec3_mul_mat3(nat_map_n64(&bodyr[i * 3]), nat_map_n64(&bodyrwr[i * 3]), nat_map_n64(&m->UV_00_2EC)),
                 (vec3_mul_mat3)(&bodyr[i * 3], &bodyrwr[i * 3], &m->UV_00_2EC));
        bodyrwr[i * 3 + 0] = bodyrwr[i * 3 + 0] + m->RWR[0];
        bodyrwr[i * 3 + 1] = bodyrwr[i * 3 + 1] + m->RWR[1];
        bodyrwr[i * 3 + 2] = bodyrwr[i * 3 + 2] + m->RWR[2];
        lastbodyrwr[i * 3 + 0] = bodyrwr[i * 3 + 0];
        lastbodyrwr[i * 3 + 1] = bodyrwr[i * 3 + 1];
        lastbodyrwr[i * 3 + 2] = bodyrwr[i * 3 + 2];
    }
}

PPRet pp_thunk_init_road(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    init_road((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_init_road = { "init_road", 0x800CF374u, "i", 'v', 32, pp_thunk_init_road, 'g' };
