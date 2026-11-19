/*
 * phys_contact_apply — applies one body-vs-face contact to a car.
 *
 * Takes the car and the contact record (face, face basis at +4, corner index at
 * +40, depth at +44). The car and all of its tire and body corner positions are moved out of the
 * face by depth along the face normal (matrix row 1), and bit 0x100000 is set in
 * car+2004. The velocity of the contact corner (linear plus angular x arm) is
 * brought into face space; the response there is -v times a factor k that depends on
 * the face type (types 5 and 6 and wall faces use the constants at 0x80123F58, the
 * rest 0x80123F5C), on mass (car+1472) and car+1592, and on the corner's
 * alignment with the normal for the vertical part. The result is taken back to
 * the car's frame and added to the corner's force accumulator at car+196+12*corner.
 * For faces of type 5 or 6, when that wheel's road code is 8 and the values are small
 * (under 4000), the z part goes to car+300 instead.
 *
 * Native: the car is a Car and the contact a ContactRecord (below: the caller's frame record as a C struct, the face a CollPoly); the corner
 * index goes through fc_corner (8 entries). The callees (vec3_mul_mat3, mat3_mul_vec3) are the native functions, called directly in the end
 * state; under the harness their registry calls are replayed (the contact record's N64 address is the one the thunk got, `harness_col`; the
 * original's frame is 24 bytes: the vectors at +0 and +12).
 *
 * ROM: 0x800C36A0 (1072 bytes)
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef phys_contact_apply   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"

typedef struct ContactRecord {
    const CollPoly *poly;     /* +0 */
    f32 m[9];                 /* +4: the face basis; the corner's face-space offset is m[3..5] */
    s16 idx;                  /* +40: the corner */
    f32 k;                    /* +44: the depth */
} ContactRecord;

#define RUN(last, first, n) _Static_assert(offsetof(Car, last) - offsetof(Car, first) == ((n) - 1) * sizeof(f32), "Car." #first " is not " #n " consecutive floats")
RUN(UV_22_30C, UV_00_2EC, 9);
RUN(BODYR_3_z_120, BODYR_0_x, 12);
RUN(TIRERWR_3_z_270, TIRERWR_0_x, 12);
RUN(BODYRWR_3_z, BODYRWR_0_x, 12);
RUN(BODYFORCE_3_z_F0, BODYFORCE_0_x, 12);
RUN(V_z_48, V_x_40, 3);
RUN(W_z, W_x, 3);

void phys_contact_apply(Car *car, const ContactRecord *col);
void (vec3_mul_mat3)(const f32 *vec, f32 *out, const f32 *mat);
void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);

static u32 harness_col;     /* the N64 address of the contact record of the call being checked (thunk only) */

/* phys_contact_apply @ 0x800C36A0 */
void phys_contact_apply(Car *car, const ContactRecord *col)
{
    s32 i;
    f32 f12;
    f32 k;
    s32 idx;
    f32 a[3];    /* the frame's +0 vector */
    f32 b[3];    /* +12 */
    f32 *const bodyr = &car->BODYR_0_x;
    f32 *const tirerwr = &car->TIRERWR_0_x;
    f32 *const bodyrwr = &car->BODYRWR_0_x;
    f32 *const force = &car->BODYFORCE_0_x;
    const f32 *const v = &car->V_x_40;
    const f32 *const w = &car->W_x;
    s32 *const roadcode[4] = { &car->roadcode_0_60C, &car->roadcode_1_610, &car->roadcode_2_614, &car->roadcode_3_618 };
    const f32 *mat = &car->UV_00_2EC;

    k = col->k;
    idx = fc_corner[NAT_IDX(col->idx, 8)];
    NAT_IDX(idx, 4);
    a[0] = k * col->m[3];
    a[1] = k * col->m[4];
    a[2] = col->m[5] * k;
    car->RWR[0] = a[0] + car->RWR[0];
    car->RWR[1] = a[1] + car->RWR[1];
    car->RWR[2] = a[2] + car->RWR[2];
    car->reckonRWR[0] = a[0] + car->reckonRWR[0];
    car->reckonRWR[1] = a[1] + car->reckonRWR[1];
    car->reckonRWR[2] = a[2] + car->reckonRWR[2];
    for (i = 0; i < 4; i++) {
        bodyrwr[i * 3 + 0] = a[0] + bodyrwr[i * 3 + 0];
        bodyrwr[i * 3 + 1] = a[1] + bodyrwr[i * 3 + 1];
        bodyrwr[i * 3 + 2] = a[2] + bodyrwr[i * 3 + 2];
        tirerwr[i * 3 + 0] = a[0] + tirerwr[i * 3 + 0];
        tirerwr[i * 3 + 1] = a[1] + tirerwr[i * 3 + 1];
        tirerwr[i * 3 + 2] = a[2] + tirerwr[i * 3 + 2];
    }
    a[0] = bodyr[idx * 3 + 1] * w[2] - bodyr[idx * 3 + 2] * w[1];
    a[1] = bodyr[idx * 3 + 2] * w[0] - bodyr[idx * 3 + 0] * w[2];
    a[2] = bodyr[idx * 3 + 0] * w[1] - bodyr[idx * 3 + 1] * w[0];
    a[0] = a[0] + v[0];
    a[1] = a[1] + v[1];
    a[2] = a[2] + v[2];
    NAT_STAGE_F32V(NAT_FRAME_ADDR(24, 0), a, 3);
    NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(24, 0), NAT_FRAME_ADDR(24, 12), nat_map_n64(mat)),
             (vec3_mul_mat3)(a, b, mat),
             nat_local_f32v(NAT_FRAME_ADDR(24, 12), b, 3));
    NAT_STAGE_F32V(NAT_FRAME_ADDR(24, 12), b, 3);
    NAT_CALL(mat3_mul_vec3(NAT_FRAME_ADDR(24, 12), NAT_FRAME_ADDR(24, 0), harness_col + 4),
             (mat3_mul_vec3)(b, a, col->m),
             nat_local_f32v(NAT_FRAME_ADDR(24, 0), a, 3));
    car->flags = car->flags | 1048576;
    i = col->poly->type & 15;
    f12 = k_contact.mass_numerator / car->mass_scale;
    if (i == 5 || (col->poly->type & 8192) || i == 6)
        k = (car->idt_638_ * f12) * k_contact.response_wall;
    else
        k = (car->idt_638_ * f12) * k_contact.response_rest;
    b[0] = -a[0] * k;
    b[2] = -a[2] * k;
    if (car->kind == 1)
        k = fabsf((mat[6] * col->m[3] + mat[7] * col->m[4]) + mat[8] * col->m[5]) * unk_80123F60 + unk_80123F64;
    else
        k = fabsf((mat[6] * col->m[3] + mat[7] * col->m[4]) + mat[8] * col->m[5]) * unk_80123F68 + unk_80123F6C;
    b[1] = ((-a[1] * f12) * car->idt_638_) * k;
    NAT_STAGE_F32V(NAT_FRAME_ADDR(24, 12), b, 3);
    NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(24, 12), NAT_FRAME_ADDR(24, 0), harness_col + 4),
             (vec3_mul_mat3)(b, a, col->m),
             nat_local_f32v(NAT_FRAME_ADDR(24, 0), a, 3));
    NAT_STAGE_F32V(NAT_FRAME_ADDR(24, 0), a, 3);
    NAT_CALL(mat3_mul_vec3(NAT_FRAME_ADDR(24, 0), NAT_FRAME_ADDR(24, 12), nat_map_n64(mat)),
             (mat3_mul_vec3)(a, b, mat),
             nat_local_f32v(NAT_FRAME_ADDR(24, 12), b, 3));
    if ((i == 5 || i == 6) && *roadcode[idx] == 8 && fabsf(b[2]) < 4.0e3f && fabsf(b[1]) < 4.0e3f) {
        car->CENTERFORCE_z = car->CENTERFORCE_z + b[2];
        force[idx * 3 + 0] = force[idx * 3 + 0] + b[0];
    } else {
        force[idx * 3 + 0] = force[idx * 3 + 0] + b[0];
        force[idx * 3 + 1] = force[idx * 3 + 1] + b[1];
        force[idx * 3 + 2] = force[idx * 3 + 2] + b[2];
    }
}

PPRet pp_thunk_phys_contact_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ContactRecord col;
    u32 c = a[1].v.i;

    harness_col = c;
    col.poly = (const CollPoly *)nat_obj_at(NAT_SID_CollPoly, (u32)nt_rd32(c));
    for (int j = 0; j < 9; j++)
        col.m[j] = nt_rdf(c + 4u + 4u * (u32)j);
    col.idx = (s16)nt_rd16(c + 40u);
    col.k = nt_rdf(c + 44u);
    phys_contact_apply((Car *)nat_ptr(a[0].v.i), &col);
    return r;
}
const PPPortInfo pp_info_phys_contact_apply = { "phys_contact_apply", 0x800C36A0u, "ii", 'v', 32, pp_thunk_phys_contact_apply, 'g' };
