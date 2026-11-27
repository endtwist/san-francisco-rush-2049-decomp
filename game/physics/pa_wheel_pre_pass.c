/*
 * phys_wheel_pre_pass -- car-vs-track collision pre-pass of phase A.
 *
 * Takes the car. The four wheels' world positions (BODYRWR) pick distinct cells of the collision grid; the face lists of those cells are decoded, and
 * each face that is not already the pending one, not a wall (0x2000), not type 15 and not marked 0x4000 is tested with face_contact (against a contact
 * record that starts empty) and marked. A pending contact is then applied (phys_contact_apply). Finally the marks are cleared, and for each wall face
 * every wheel's movement since the previous tick (lastBODYRWR) is tested against it (trk_poly_test, trk_road_tube); a wheel that crossed into the
 * wall produces a contact that is applied. At the end the previous positions (12 floats) are overwritten with the current ones.
 * 250, -5 and 1 are immediates.
 *
 * The contact record is a local ContactRecord, the faces are CollPoly records (g_polys), the car's world and previous positions are runs of
 * consecutive floats of it, and the four grid cells it remembers are words of the car. The collision data queries are those of coll_native.c.
 *
 * ROM: 0x800C6404  phys_wheel_pre_pass
 */
#include "physics/contact_native.h"

_Static_assert(offsetof(Car, BODYRWR_3_z) - offsetof(Car, BODYRWR_0_x) == 11 * sizeof(f32), "Car.BODYRWR is not 12 consecutive floats");
_Static_assert(offsetof(Car, lastBODYRWR_11) - offsetof(Car, lastBODYRWR_0) == 11 * sizeof(f32), "Car.lastBODYRWR is not 12 consecutive floats");
_Static_assert(offsetof(Car, wheel_cell_3) - offsetof(Car, wheel_cell_0) == 3 * sizeof(const u8 *), "the four grid cells of the car are not consecutive");

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void phys_wheel_pre_pass(Car *car);

#define FRAME_LIST_ENTRIES 142      /* the most face indices the four cells list together */

#define WHEELS 4
#define FACE_SOLID_WALL 0x2000
#define FACE_MARK 0x4000
#define FACE_KIND_NONE 15
#define START_DEPTH 250.0f
#define WALL_DEPTH_LIMIT -5.0f

void phys_wheel_pre_pass(Car *car)
{
    ContactRecord hit;
    u16 list[FRAME_LIST_ENTRIES];     /* the face indices of the cells met, in the order they were decoded */
    s16 slots[WHEELS];                /* the slot of each distinct cell */
    const u8 *cells[WHEELS];                /* the distinct cells under the wheels */
    f32 offset[3];                    /* the wheel's offset from the face, then its movement since the last tick */
    f32 depth;                        /* the depth of the wheel in the face */
    f32 move[3];                      /* the wheel's movement in face space */
    f32 basis[9];                     /* the face basis the polygon test and the tube refinement write */
    s16 vertex;                       /* the edge of the face under test */
    f32 *const body_world = &car->BODYRWR_0_x;
    f32 *const body_last = &car->lastBODYRWR_0;
    const u8 **const wheel_cell = &car->wheel_cell_0;
    s32 n = 0;
    s32 cnt = 0;
    s32 i;
    s32 k;
    s32 j;

    memset(&hit, 0, sizeof hit);
    for (i = 0; i < WHEELS; i++) {
        f32 x = coll_floor(body_world[3 * i + 0]);
        f32 z = coll_floor(body_world[3 * i + 2]);
        s16 slot = 0;
        const u8 *cell = coll_cell_find(wheel_cell[i], (s16)pp_f2i_s32(x), (s16)pp_f2i_s32(z), &slot);
        s32 fresh = 1;

        if (cell == NULL)
            continue;
        for (j = n - 1; j >= 0; j--) {
            if (cell == cells[j] && slot == slots[j]) {
                fresh = 0;
                break;
            }
        }
        if (fresh) {
            slots[n] = (s16)slot;
            cells[n] = cell;
            n++;
        }
    }
    for (k = 0; k < n; k++) {
        const u8 *cell = cells[k];
        s32 slot = slots[k];
        s32 t = (s32)coll_u16(cell + 12 + 2 * slot);
        const u8 *src;
        s32 end;

        if ((16 << (slot & 31)) & (s32)coll_u8(cell + 3))
            t |= 0x10000;
        if (t == 0)
            continue;
        src = g_polylists + t;
        end = (s32)coll_u8(src);
        if (cnt + end > FRAME_LIST_ENTRIES)
            pp_fault("phys_wheel_pre_pass: the face lists of the cells are longer than the frame's list", (u32)(cnt + end));
        coll_list_decode(src + 1, end, &list[cnt], 0);
        end = end + cnt;
        for (j = cnt; j < end; j++) {
            CollPoly *face = coll_face(list[j]);

            if (hit.poly == face)
                continue;
            if (!(face->type & FACE_MARK) && !(face->type & FACE_SOLID_WALL) && (face->type & 15) != FACE_KIND_NONE) {
                phys_face_contact(car, face, &hit);
                face->type = (u16)(face->type | FACE_MARK);
            }
        }
        cnt = end;
    }
    if (hit.poly != NULL)
        phys_contact_apply(car, &hit);
    for (k = 0; k < cnt; k++) {
        CollPoly *face = coll_face(list[k]);

        face->type = (u16)(face->type & 0xBFFF);
        if (!(face->type & FACE_SOLID_WALL))
            continue;
        for (j = 0; j != WHEELS; j++) {
            const s32 corner = fc_corner[j];
            const f32 *world = &body_world[3 * corner];
            const f32 *last = &body_last[3 * corner];
            s32 c;

            depth = START_DEPTH;
            if (coll_poly_test(face, world, last, offset, &depth, &vertex, basis, WALL_DEPTH_LIMIT) == 0)
                continue;
            coll_road_tube((u16)vertex, &body_world[3 * j], offset, basis, 0.0f);
            depth = offset[1];
            if (depth < WALL_DEPTH_LIMIT || 0.0f <= depth)
                continue;
            for (c = 0; c < 3; c++)
                offset[c] = world[c] - last[c];
            memcpy(hit.m, basis, sizeof hit.m);
            mat3_mul_vec3(offset, move, hit.m);
            if (0.0f <= move[1])
                continue;
            hit.poly = face;
            hit.idx = (s16)j;
            hit.edge = (s16)j;
            hit.k = -depth;
            phys_contact_apply(car, &hit);
        }
    }
    for (i = 0; i < 12; i++)
        body_last[i] = body_world[i];
}
