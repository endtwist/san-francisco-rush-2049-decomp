/*
 * movcoll_rotate — rotates the moving-collision items of one object.
 * Takes a tag, an origin vector and two 3x3 matrices. For every item in the
 * moving-collision table (word at 0x801525EC, 32-byte items, count at 0x8015267C)
 * with that tag: the item's rest-pose face matrix (nine s16 at 2^-14) is
 * multiplied by both matrices and stored in the output record (0x801497F8, 24 bytes
 * per record) as nine s16 scaled by 16384; the item's rest vertex (position s16 with
 * 5-bit fractions, 1/32 units) is moved relative to the origin through both
 * matrices and stored back into the vertex table (word at 0x8015201C, 8 bytes per
 * vertex).
 *
 * Native: the items are MovcollItem heap records behind movcoll_items, the output records CollPoly (g_polys) and CollVert (g_verts), each made
 * at its N64 address (nat_obj_at) as movcoll_restore_tag does; the big-endian s16 of an item's rest pose are decoded from its byte members.
 * The origin and matrices are typed parameters (the thunk copies them from the caller's words); the callees (mat3_mul, vec3_mul_mat3) are
 * the native functions, called directly in the end state; under the harness their registry calls are replayed with the operand addresses
 * the thunk got (`harness_*`) and the original's frame (112 bytes: integers +0, vectors +12 and +24, matrices +36 and +72).
 *
 * ROM: 0x800BF838 (944 bytes)  movcoll_rotate
 * ROM: 0x800AD650 (228 bytes)  trk_poly_mat
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef movcoll_rotate   /* rom_calls.h names the callers' macros; this file defines the functions */
#undef trk_poly_mat
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void movcoll_rotate(s32 tag, const f32 *origin, const f32 (*m1)[3], const f32 (*m2)[3]);
void (vec3_mul_mat3)(const f32 *vec, f32 *out, const f32 *mat);
void (mat3_mul)(const f32 (*m)[3], const f32 (*in)[3], f32 (*out)[3]);

static u32 harness_origin, harness_m1, harness_m2;     /* the N64 addresses of the operands of the call being checked (thunk only) */

/* a big-endian s16 of the item's byte members */
static s16 be_s16(const u8 *p)
{
    return (s16)((p[0] << 8) | p[1]);
}

/* trk_poly_mat @ 0x800AD650: the nine s16 of an item's rest pose as a float matrix (units of 2^-14) */
static void trk_poly_mat(const u8 *p, f32 (*o)[3])
{
    s32 k;

    for (k = 0; k < 9; k++)
        o[k / 3][k % 3] = (f32)be_s16(p + 2 * k) * 6.1035156e-5f;
}

/* the frame words as the original's frame held them before a replayed call (nat_stage.h: the callee's recorded effect lists changed words only) */
static void stage_frame(f32 (*mat)[3], f32 (*mat2)[3], const f32 *va, const f32 *vb)
{
    if (NAT_HARNESS()) {
        nat_stage_f32v(NAT_FRAME_ADDR(112, 36), &mat[0][0], 9);
        nat_stage_f32v(NAT_FRAME_ADDR(112, 72), &mat2[0][0], 9);
        nat_stage_f32v(NAT_FRAME_ADDR(112, 12), va, 3);
        nat_stage_f32v(NAT_FRAME_ADDR(112, 24), vb, 3);
    }
}

/* movcoll_rotate @ 0x800BF838 */
void movcoll_rotate(s32 tag, const f32 *origin, const f32 (*m1)[3], const f32 (*m2)[3])
{
    s32 i;
    s32 k;
    u32 items = nat_map_n64(movcoll_items);
    u32 polys = nat_map_n64(g_polys);
    u32 verts = nat_map_n64(g_verts);
    f32 mat[3][3];     /* +36 */
    f32 mat2[3][3];    /* +72 */
    f32 va[3];         /* +12 */
    f32 vb[3];         /* +24 */
    s32 fix[3];        /* +0 */

    memset(mat, 0, sizeof mat);
    memset(mat2, 0, sizeof mat2);
    memset(va, 0, sizeof va);
    memset(vb, 0, sizeof vb);
    if (NAT_HARNESS()) {     /* the original's frame words at entry: stale values that a callee which leaves a word as it was does not rewrite */
        nat_local_f32v(NAT_FRAME_ADDR(112, 72), &mat2[0][0], 9);
        nat_local_f32v(NAT_FRAME_ADDR(112, 12), va, 3);
        nat_local_f32v(NAT_FRAME_ADDR(112, 24), vb, 3);
    }
    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {
        MovcollItem *item = (MovcollItem *)nat_obj_at(NAT_SID_MovcollItem, items + (u32)i * 32u);

        if (tag == item->id) {
            CollPoly *out;
            CollVert *pt;
            u16 frac = (u16)((item->vertex_data[6] << 8) | item->vertex_data[7]);

            trk_poly_mat(item->poly_data, mat);
            stage_frame(mat, mat2, va, vb);
            NAT_CALL(mat3_mul(harness_m1, NAT_FRAME_ADDR(112, 36), NAT_FRAME_ADDR(112, 72)),
                     (mat3_mul)(m1, mat, mat2),
                     nat_local_f32v(NAT_FRAME_ADDR(112, 72), &mat2[0][0], 9));
            stage_frame(mat, mat2, va, vb);
            NAT_CALL(mat3_mul(harness_m2, NAT_FRAME_ADDR(112, 72), NAT_FRAME_ADDR(112, 36)),
                     (mat3_mul)(m2, mat2, mat),
                     nat_local_f32v(NAT_FRAME_ADDR(112, 36), &mat[0][0], 9));
            out = (CollPoly *)nat_obj_at(NAT_SID_CollPoly, polys + item->poly * 24u);
            for (k = 0; k < 9; k++)
                out->body[k] = pp_f2i_s16(mat[k / 3][k % 3] * 16384.0f);
            va[0] = (f32)((be_s16(&item->vertex_data[0]) << 5) + ((frac & 31744) >> 10)) * 0.03125f;
            va[1] = (f32)((be_s16(&item->vertex_data[2]) << 5) + ((frac & 992) >> 5)) * 0.03125f;
            va[2] = (f32)((be_s16(&item->vertex_data[4]) << 5) + (frac & 31)) * 0.03125f;
            vb[0] = va[0] - origin[0];
            vb[1] = va[1] - origin[1];
            vb[2] = va[2] - origin[2];
            stage_frame(mat, mat2, va, vb);
            NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(112, 24), NAT_FRAME_ADDR(112, 12), harness_m1),
                     (vec3_mul_mat3)(vb, va, &m1[0][0]),
                     nat_local_f32v(NAT_FRAME_ADDR(112, 12), va, 3));
            stage_frame(mat, mat2, va, vb);
            NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(112, 12), NAT_FRAME_ADDR(112, 24), harness_m2),
                     (vec3_mul_mat3)(va, vb, &m2[0][0]),
                     nat_local_f32v(NAT_FRAME_ADDR(112, 24), vb, 3));
            va[0] = vb[0] + origin[0];
            va[1] = vb[1] + origin[1];
            va[2] = vb[2] + origin[2];
            fix[0] = pp_f2i_s32(va[0] * 32.0f);
            fix[1] = pp_f2i_s32(va[1] * 32.0f);
            fix[2] = pp_f2i_s32(va[2] * 32.0f);
            pt = (CollVert *)nat_obj_at(NAT_SID_CollVert, verts + item->vertex * 8u);
            pt->frac = (u16)(((fix[0] & 31) << 10) + ((fix[1] & 31) << 5) + (fix[2] & 31));
            pt->pos[0] = (s16)(fix[0] >> 5);
            pt->pos[1] = (s16)(fix[1] >> 5);
            pt->pos[2] = (s16)(fix[2] >> 5);
        }
    }
}

PPRet pp_thunk_movcoll_rotate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 origin[3];
    f32 m1[3][3];
    f32 m2[3][3];

    harness_origin = a[1].v.i;
    harness_m1 = a[2].v.i;
    harness_m2 = a[3].v.i;
    for (int j = 0; j < 3; j++)
        origin[j] = nt_rdf(a[1].v.i + 4u * (u32)j);
    for (int j = 0; j < 9; j++) {
        m1[j / 3][j % 3] = nt_rdf(a[2].v.i + 4u * (u32)j);
        m2[j / 3][j % 3] = nt_rdf(a[3].v.i + 4u * (u32)j);
    }
    movcoll_rotate((s32)a[0].v.i, origin, (const f32 (*)[3])m1, (const f32 (*)[3])m2);
    return r;
}
const PPPortInfo pp_info_movcoll_rotate = { "movcoll_rotate", 0x800BF838u, "iiii", 'v', 32, pp_thunk_movcoll_rotate, 'g' };
