/*
 * phys_face_contact — tests a car's body box against one collision face and records the deepest contact.
 *
 * Takes the car, a collision face (CollPoly) and the contact record "hit"
 * that the wall pre-pass shares between faces. Vertex 0 of the face is the origin
 * of face space. The four body corners (BODYRWR) are taken into face space; a
 * second set, pushed along the car's wheel-height vector (by -3 for face types 5 and 6, else
 * -4.5 or -0.5 depending on how upright the face is against it), completes an
 * 8-corner box. Each of the 8 box edges (fc_edges) that crosses the face plane is
 * clipped against the face outline, and the deepest one whose moving corner heads
 * into the face wins.
 * Faces of type 4, 7 and 3 are triggers instead of surfaces (armed only when the
 * car's race record has pl_excluded and clear zero and the car's respawn is -1): type 4 sets
 * the car's enabled flag (and in game modes 4 and 6 calls the battle hit event); type 7 sets the car's index byte and
 * starts a respawn; type 3 does the same, plays sound 21 for a local player when
 * sound is on, and returns at its first clipped edge.
 * A winning contact is stored in hit when hit is empty. Otherwise the shallower of
 * the two is applied (phys_contact_apply) and the function calls itself for the
 * other, so at most one face stays pending.
 *
 * ROM: 0x800C5644 (3520 bytes)
 * Native: takes the car, the face and a ContactRecord (contact_native.h). The face basis (mtx), the box (pts), the outline (pv) and the vectors are
 * locals; the face's body is the s16 basis (CollPoly.body) and its vertices are CollVert records (the vertex table is made record by record at
 * its address). trk_poly_mat, mat3_mul_vec3, mat3_copy, phys_contact_apply, car_respawn_start, snd_play and the recursion are native functions,
 * called directly. The vertex index list is untyped road data: trk_vidx_decode stays a registry call and its result is read from the word of
 * the original's 608-byte frame it wrote (+568). The battle hit event (0x803914B4) is not native.
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c, 0x8008D6B0=math/mat3_copy.c, 0x800AD650=track/trk_poly_mat.c, 0x800C36A0=physics/phys_contact_apply.c, 0x800C5644=physics/pa_face_contact.c, 0x800C54F0=cars/car_respawn_start.c, 0x80092360=audio/snd_play.c
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "physics/contact_native.h"
#include "rom_calls.h"
#undef mat3_mul_vec3          /* the converted functions, called directly */
#undef phys_contact_apply
#undef mat3_copy
#undef car_respawn_start
#undef snd_play

_Static_assert(offsetof(Car, BODYRWR_3_z) - offsetof(Car, BODYRWR_0_x) == 11 * sizeof(f32), "Car.BODYRWR is not 12 consecutive floats");
_Static_assert(offsetof(Car, lastBODYRWR_11) - offsetof(Car, lastBODYRWR_0) == 11 * sizeof(f32), "Car.lastBODYRWR is not 12 consecutive floats");
_Static_assert(offsetof(Car, unk_768) - offsetof(Car, unk_760) == 2 * sizeof(f32), "the three wheel heights from unk_760 are not consecutive");

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void mat3_copy(const f32 *src, f32 *dst);
void pp_trk_poly_mat(const s16 *frame, f32 *out);
void car_respawn_start(s16 slot, s32 arg1);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

#define FRAME_SIZE 608
#define FRAME_VERTEX_INDEX 568      /* the vertex indices (u16) trk_vidx_decode writes */
#define FRAME(off) NAT_FRAME_ADDR(FRAME_SIZE, (off))

#define MAX_FACE_VERTICES 15
#define BOX_CORNERS 8
#define BOX_EDGES 8
#define FACE_KIND_BATTLE_SPLASH 4
#define FACE_KIND_RESPAWN_SOUND 3
#define FACE_KIND_RESPAWN 7
#define SOUND_RESPAWN 21
#define SLOT_KIND_LOCAL 6

/* the x, y and z of a vertex, in 1/32 units with the three 5-bit fractions packed into one halfword */
static f32 vertex_x(const CollVert *v) { return (f32)((v->pos[0] * 32) + ((v->frac & 0x7C00) >> 10)) * 0.03125f; }
static f32 vertex_y(const CollVert *v) { return (f32)((v->pos[1] * 32) + ((v->frac & 0x3E0) >> 5)) * 0.03125f; }
static f32 vertex_z(const CollVert *v) { return (f32)((v->pos[2] * 32) + (v->frac & 0x1F)) * 0.03125f; }

/* the s16 a registry callee left in the frame at `addr` */
static u32 frame_u16(u32 addr)
{
    return (u16)(nat_ld_u32(addr & ~3u) >> ((addr & 2u) ? 0 : 16));
}

/* corner k of the box edge table: the byte at fc_edges[k] */
static s32 edge_corner(s32 k) { return NAT_AT(fc_edges, k).unk_0; }

/* trigger gate of types 3/4/7: the race record's pl_excluded and clear bytes and the car's respawn */
static s32 trigger_armed(const Car *car, s32 slot)
{
    const CarData *record = &NAT_AT(game_car, slot);

    return record->pl_excluded == 0 && record->clear == 0 && car->respawn == -1;
}

void phys_face_contact(Car *car, const CollPoly *face, ContactRecord *hit);

/* phys_face_contact @ 0x800C5644 */
void phys_face_contact(Car *car, const CollPoly *face, ContactRecord *hit)
{
    u16 index[MAX_FACE_VERTICES + 1];  /* the frame's +568: the face's vertex indices */
    f32 origin[3];                      /* +552: vertex 0 */
    f32 d[3];                           /* +540 */
    f32 pts[BOX_CORNERS][3];            /* +444: the four body corners in face space, then the four pushed ones */
    f32 pv_x[MAX_FACE_VERTICES + 1];    /* +316: the outline in face space (x and z of vertices 1 .. n-1) */
    f32 pv_z[MAX_FACE_VERTICES + 1];
    f32 mtx[9];                         /* +280: the face basis */
    f32 *const body_world = &car->BODYRWR_0_x;
    f32 *const body_last = &car->lastBODYRWR_0;
    s32 converted = 0;                  /* +276: the outline has been taken */
    f32 best;                           /* +256: the deepest contact so far */
    s32 best_corner;                    /* +220 */
    s32 best_edge = 0;                  /* +216 */
    s32 n;
    s32 type;
    s32 i;
    s32 e;
    f32 scale;
    const CollVert *first;

    memset(index, 0, sizeof index);
    memset(pv_x, 0, sizeof pv_x);
    memset(pv_z, 0, sizeof pv_z);
    n = face->cnt & 15;
    (void)trk_vidx_decode(g_vidx + (u32)(u16)face->off, (u32)n, FRAME(FRAME_VERTEX_INDEX));
    for (i = 0; i < n; i++)
        index[nat_idx(i, MAX_FACE_VERTICES + 1)] = (u16)frame_u16(FRAME(FRAME_VERTEX_INDEX) + 2u * (u32)i);
    first = coll_vert(index[0]);
    origin[0] = vertex_x(first);
    origin[1] = vertex_y(first);
    origin[2] = vertex_z(first);
    pp_trk_poly_mat(face->body, mtx);
    for (i = 0; i < 4; i++) {
        const f32 *corner = &body_world[3 * fc_corner[nat_idx(i, 8)]];

        d[0] = corner[0] - origin[0];
        d[1] = corner[1] - origin[1];
        d[2] = corner[2] - origin[2];
        mat3_mul_vec3(d, pts[i], mtx);
    }
    type = face->type & 15;
    if (type == 5 || type == 6) {
        scale = -3.0f;
    } else {
        f32 dot = car->unk_768 * mtx[5] + (mtx[3] * car->unk_760 + mtx[4] * car->unk_764);

        scale = dot < fc_up_dot_min ? -4.5f : -0.5f;
    }
    mat3_mul_vec3(&car->unk_760, d, mtx);
    {
        f32 sx = d[0] * scale;
        f32 sy = d[1] * scale;
        f32 sz = d[2] * scale;

        for (i = 0; i < 4; i++) {
            pts[4 + i][0] = sx + pts[i][0];
            pts[4 + i][1] = sy + pts[i][1];
            pts[4 + i][2] = sz + pts[i][2];
        }
    }
    best = 0.0f;
    best_corner = -1;
    for (e = 0; e < BOX_EDGES; e++) {
        s32 ka = edge_corner(e);
        s32 kb = edge_corner(8 + e);
        const f32 *p0 = pts[nat_idx(ka, BOX_CORNERS)];
        const f32 *p1 = pts[nat_idx(kb, BOX_CORNERS)];
        f32 y0 = p0[1];
        f32 y1 = p1[1];
        f32 x0;
        f32 z0;
        f32 dx;
        f32 dz;
        f32 dy;
        f32 u;
        f32 t;
        f32 hit_x;      /* +204: where the edge crosses the face plane */
        f32 hit_z;      /* +200 */
        f32 px;
        f32 pz;
        f32 depth;
        s32 k;

        if (!(y0 * y1 < 0.0f))
            continue;
        if (converted == 0) {
            s32 j;

            converted = 1;
            for (j = n - 1; j > 0; j--) {
                const CollVert *w = coll_vert(index[j]);

                pv_x[j] = vertex_x(w);
                pv_z[j] = vertex_z(w);
            }
        }
        x0 = p0[0];
        z0 = p0[2];
        dx = p1[0] - x0;
        dz = p1[2] - z0;
        if (y1 == y0)
            continue;
        dy = y1 - y0;
        px = pv_x[1];
        u = y0 / dy;
        u = __builtin_fabsf(u);
        hit_x = x0 + dx * u;
        hit_z = z0 + dz * u;
        if (0.0f < dy) {
            t = u;
            dx = -dx;
            dz = -dz;
        } else {
            t = 1.0f - u;
        }
        if (0.0f < -px * hit_z)
            continue;
        pz = 0.0f;
        if (!(dz == 0.0f)) {
            f32 q = -hit_z / dz;

            if (0.0f < q && q < t)
                t = q;
        }
        if (n >= 3) {
            s32 outside = 0;
            s32 m;

            for (m = 2; m < n; m++) {
                f32 vx = pv_x[m];
                f32 vz = pv_z[m];
                f32 ex = vx - px;
                f32 ez = vz - pz;
                f32 c1 = ex * (hit_z - pz);
                f32 c2 = (hit_x - px) * ez;
                f32 a;
                f32 b;

                if (c1 < c2) {
                    outside = 1;
                    break;
                }
                a = ex * dz;
                b = ez * dx;
                if (!(b == a)) {
                    f32 q = (c2 - c1) / (a - b);

                    if (0.0f < q && q < t)
                        t = q;
                }
                px = vx;
                pz = vz;
            }
            if (outside)
                continue;
        }
        {
            f32 c1 = pz * hit_x;
            f32 c2 = px * hit_z;
            f32 a;
            f32 b;

            if (c1 < c2)
                continue;
            a = px * dz;
            type = face->type & 15;
            b = pz * dx;
            if (!(b == a)) {
                f32 q = (c1 - c2) / (a - b);

                if (0.0f < q && q < t)
                    t = q;
            }
        }
        if (type == FACE_KIND_BATTLE_SPLASH) {
            s32 slot = car->slot_7C6;

            if (trigger_armed(car, slot)) {
                s32 mode = game_mode;

                if (mode == 6 || mode == 4)
                    pp_call_v(0x803914B4u, "iiii", "battle_hit_event", 4, pp_ai((u32)(s32)(s8)slot), pp_ai((u32)(s32)(s8)slot), pp_ai((u32)-1),
                              pp_ai((u32)(s32)(s8)slot));
                car->enabled = 1;
            }
        } else if (type == FACE_KIND_RESPAWN) {
            s32 slot = car->slot_7C6;

            if (trigger_armed(car, slot)) {
                car->index = 1;
                car_respawn_start((s16)slot, 1);
            }
        } else if (type == FACE_KIND_RESPAWN_SOUND) {
            s32 slot = car->slot_7C6;

            if (!trigger_armed(car, slot))
                return;
            car->index = 1;
            car_respawn_start((s16)slot, 1);
            if (NAT_AT(slots, car->slot_7C6).kind_7 != SLOT_KIND_LOCAL)
                return;
            if (sfx_enable.unk_0 == 0)
                return;
            pp_snd_play(SOUND_RESPAWN, 0, 1, 2);
            return;
        }
        t = t * dy;
        if (t < 0.0f)
            t = -t;
        if (!(best < t))
            continue;
        depth = -y0 / y1;
        k = depth < 1.0f ? ka : kb;
        {
            const s32 corner = fc_corner[nat_idx(k, 8)];

            origin[0] = body_world[3 * corner + 0] - body_last[3 * corner + 0];
            origin[1] = body_world[3 * corner + 1] - body_last[3 * corner + 1];
            origin[2] = body_world[3 * corner + 2] - body_last[3 * corner + 2];
        }
        mat3_mul_vec3(origin, d, mtx);
        if (0.0f <= d[1])
            continue;
        best = t;
        best_edge = e;
        best_corner = k;
    }
    if (best_corner < 0)
        return;
    if (hit->poly == NULL) {
        hit->poly = face;
        mat3_copy(mtx, hit->m);
        hit->idx = (s16)best_corner;
        hit->edge = (s16)best_edge;
        hit->k = best;
        return;
    }
    if (hit->k < best) {
        phys_contact_apply(car, hit);
        hit->poly = NULL;
        phys_face_contact(car, face, hit);
        return;
    }
    {
        const CollPoly *older = hit->poly;

        hit->poly = face;
        mat3_copy(mtx, hit->m);
        hit->idx = (s16)best_corner;
        hit->edge = (s16)best_edge;
        hit->k = best;
        phys_contact_apply(car, hit);
        hit->poly = NULL;
        phys_face_contact(car, older, hit);
    }
}

PPRet pp_thunk_phys_face_contact(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ContactRecord hit;
    u32 c = a[2].v.i;
    int j;

    /* the contact record is the caller's frame word by word */
    hit.poly = nat_ld_u32(c) != 0 ? (const CollPoly *)nat_obj_at(NAT_SID_CollPoly, nat_ld_u32(c)) : NULL;
    for (j = 0; j < 9; j++)
        hit.m[j] = nat_ld_f32(c + 4u + 4u * (u32)j);
    hit.idx = (s16)(nat_ld_u32(c + 40u) >> 16);
    hit.edge = (s16)(nat_ld_u32(c + 40u));
    hit.k = nat_ld_f32(c + 44u);
    phys_face_contact((Car *)nat_ptr(a[0].v.i), (const CollPoly *)nat_obj_at(NAT_SID_CollPoly, a[1].v.i), &hit);
    nat_st_u32(c, hit.poly ? nat_map_n64(hit.poly) : 0);
    for (j = 0; j < 9; j++)
        nat_st_f32(c + 4u + 4u * (u32)j, hit.m[j]);
    nat_st_u32(c + 40u, ((u32)(u16)hit.idx << 16) | (u16)hit.edge);
    nat_st_f32(c + 44u, hit.k);
    return r;
}
const PPPortInfo pp_info_phys_face_contact = { "phys_face_contact", 0x800C5644u, "iii", 'v', 32, pp_thunk_phys_face_contact, 'h' };
