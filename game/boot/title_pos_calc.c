/*
 * title_pos_calc — projects a 3D UI point to screen coordinates.
 *
 * The camera-space point p = M (node - pos), with the 3x3 matrix M at the start of gfx and the camera position pos at
 * gfx +0x24 (twelve floats). The depth is clamped to at least 2.5. For screen record idx (arr_8017A510): x = p.x / d * invx * w
 * + nearz and y = farz - p.y / d * invy * h, each stored as an s16 in xy (below -32768.0 gives 0x8000, above the limit
 * unk_80123BD4 / unk_80123BD8 gives 0x7FFF, else the truncated value). p goes to cam when cam is not NULL.
 *
 * dc-inline: 0x800A61B0   (mat3_mul_vec3 is a native function called directly)
 *
 * ROM: 0x800A6244 (main image; the registry label of the generated port, "brake_light_update", is wrong)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_view.h"
#include "rom_calls.h"
#undef title_pos_calc   /* rom_calls.h: the registry call macro of this function */
#undef mat3_mul_vec3    /* the native function (game/math/mat3_mul_vec3.c) is called directly */

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy)
{
    f32 d[3], p[3], inv, x, y;
    const arr_8017A510_t *rec;

    d[0] = node[0] - gfx[9];
    d[1] = node[1] - gfx[10];
    d[2] = node[2] - gfx[11];
    mat3_mul_vec3(d, p, gfx);
    if (p[2] < 2.5f)
        p[2] = 2.5f;
    inv = 1.0f / p[2];
    NAT_IDX(idx, 4);
    rec = &arr_8017A510[idx];
    x = p[0] * inv * rec->invx * rec->w + rec->nearz;
    y = rec->farz - p[1] * inv * rec->invy * rec->h;
    if (x < -32768.0f)
        xy[0] = (s16)0x8000;
    else if (unk_80123BD4 < x)
        xy[0] = 0x7FFF;
    else
        xy[0] = (s16)pp_f2i_s32(x);
    if (y < -32768.0f)
        xy[1] = (s16)0x8000;
    else if (unk_80123BD8 < y)
        xy[1] = 0x7FFF;
    else
        xy[1] = (s16)pp_f2i_s32(y);
    if (cam != NULL) {
        cam[0] = p[0];
        cam[1] = p[1];
        cam[2] = p[2];
    }
}

PPRet pp_thunk_title_pos_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 node[3], gfx[12], cam[3];
    s16 xy[2];
    u32 acam = a[3].v.i, axy = a[4].v.i;
    u8 b[4];
    nat_f32_in(node, a[1].v.i, 3);
    nat_f32_in(gfx, a[2].v.i, 9);
    nat_f32_in(gfx + 9, a[2].v.i + 0x24u, 3);
    title_pos_calc((s32)a[0].v.i, node, gfx, acam ? cam : NULL, xy);
    b[0] = (u8)((u16)xy[0] >> 8); b[1] = (u8)xy[0];
    b[2] = (u8)((u16)xy[1] >> 8); b[3] = (u8)xy[1];
    nat_bytes_out(b, axy, 2);
    nat_bytes_out(b + 2, axy + 2u, 2);
    if (acam)
        nat_f32_out(cam, acam, 3);
    return r;
}
const PPPortInfo pp_info_title_pos_calc = { "title_pos_calc", 0x800A6244u, "iiiii", 'v', 32, pp_thunk_title_pos_calc, 'h' };
