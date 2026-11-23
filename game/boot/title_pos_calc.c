/*
 * title_pos_calc — projects a 3D UI point to screen coordinates.
 *
 * The camera-space point p = M (node - pos), with the 3x3 matrix M at the start of gfx and the camera position pos at
 * gfx +0x24 (twelve floats). The depth is clamped to at least 2.5. For the screen record idx: x = p.x / d * invx * w
 * + nearz and y = farz - p.y / d * invy * h, each stored as an s16 in xy (below -32768.0 gives 0x8000, above the
 * float limit of its axis gives 0x7FFF, else the truncated value). p goes to cam when cam is not NULL.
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

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy)
{
    f32 d[3], p[3], inv, x, y;
    const ViewDesc *rec;

    d[0] = node[0] - gfx[9];
    d[1] = node[1] - gfx[10];
    d[2] = node[2] - gfx[11];
    mat3_mul_vec3(d, p, gfx);
    if (p[2] < 2.5f)
        p[2] = 2.5f;
    inv = 1.0f / p[2];
    NAT_IDX(idx, 4);
    rec = &view_projections[idx];
    x = p[0] * inv * rec->invx * rec->w + rec->nearz;
    y = rec->farz - p[1] * inv * rec->invy * rec->h;
    if (x < -32768.0f)
        xy[0] = (s16)0x8000;
    else if (screen_x_limit < x)
        xy[0] = 0x7FFF;
    else
        xy[0] = (s16)pp_f2i_s32(x);
    if (y < -32768.0f)
        xy[1] = (s16)0x8000;
    else if (screen_y_limit < y)
        xy[1] = 0x7FFF;
    else
        xy[1] = (s16)pp_f2i_s32(y);
    if (cam != NULL) {
        cam[0] = p[0];
        cam[1] = p[1];
        cam[2] = p[2];
    }
}
