/*
 * view_fog_update — per-frame fog and clip range of each view.
 *
 * Sets each view's fog and clip range from per-player-count tables (0x8011E810
 * and 0x8011E7F0) and adjusts them.
 *
 * Native: the view is arr_8017A510[index], the three tables are the roots view_clip_tab (s16: fog distance, then near clip 16 words on) and
 * view_fog_tab (f32), indexed by num_humans * 4 + sel as the original's byte offsets num_humans * 8 + sel * 2 and num_humans * 16 + sel * 4
 * come to; every index is bounded by its table. The per-track region list is fog_region_tab.list[track] (a FogRegionList: regions ended by a zero
 * radius, at most 32; the retail data holds null pointers there, so the lists are not exercised by any recorded call). pos is the three floats of a
 * position.
 *
 * ROM: 0x800AB18C (924 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void view_fog_update(s32 index, const f32 *pos);

/* view_fog_update @ 0x800AB18C */
void view_fog_update(s32 index, const f32 *pos)
{
    arr_8017A510_t *view;
    const FogRegionList *region;
    s32 i;
    s32 nearest;
    s16 dist;
    s16 closest;
    f32 dx;
    f32 dz;
    f32 ratio;
    s32 row;

    if (unk_8013F1D8) {
        view = &arr_8017A510[NAT_IDX(index, 4)];
        row = num_humans * 4 + unk_8013F1D8;     /* the word of the first table; the near clip table starts 16 words on */
        view->near_clip = (u16)view_clip_tab.w[NAT_IDX(16 + row, 36)];
        view->far_clip = 1000;
        view->fog = (f32)view_clip_tab.w[NAT_IDX(row, 36)];
        fog.value = view_fog_tab.f[NAT_IDX(row, 18)];
        region = fog_region_tab.list[NAT_IDX(track_index, 15)];
        if (region) {
            nearest = -1;
            closest = 32767;
            for (i = 0; region->radius[NAT_IDX(i, 32)]; i++) {
                dx = (f32)(s32)region->x[i] - pos[0];
                dz = (f32)(s32)region->z[i] - pos[2];
                dist = pp_f2i_s16(sqrtf(dx * dx + dz * dz));
                if (dist < region->radius[i] && dist < closest) {
                    nearest = i;
                    closest = dist;
                }
            }
            if (nearest >= 0) {
                if ((f32)(s32)region->radius[nearest] <= view->fog) {
                    ratio = (f32)closest / (f32)(s32)region->radius[nearest];
                } else {
                    if ((f32)(s32)closest < view->fog - (f32)(s32)region->fog[nearest]) {
                        ratio = (f32)(s32)closest / (view->fog - (f32)(s32)region->fog[nearest]);
                    } else {
                        return;
                    }
                }
                view->near_clip = pp_f2i_u16((f32)(s32)region->near_clip[nearest] + ratio * (f32)(view->near_clip - region->near_clip[nearest]));
                view->far_clip = pp_f2i_u16((f32)(s32)region->far_clip[nearest] + ratio * (f32)(view->far_clip - region->far_clip[nearest]));
                if (view->near_clip > view->far_clip - 4) {
                    view->near_clip = (u16)(view->far_clip - 4);
                }
                view->fog = (f32)(s32)region->fog[nearest] + ratio * (view->fog - (f32)(s32)region->fog[nearest]);
                fog.value = (f32)(s32)region->fog[nearest] + ratio * (fog.value - (f32)(s32)region->fog[nearest]);
            }
        }
    }
}

PPRet pp_thunk_view_fog_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* the region lists are data the model does not own: the import leaves a pointer to one as a token, the harness makes the list object */
    for (int t = 0; t < 15; t++) {
        FogRegionList *l = fog_region_tab.list[t];

        if (l && nat_is_token(l))
            fog_region_tab.list[t] = (FogRegionList *)nat_obj_at(NAT_SID_FogRegionList, nat_map_n64(l));
    }
    view_fog_update((s32)a[0].v.i, (const f32 *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_view_fog_update = { "view_fog_update", 0x800AB18Cu, "ii", 'v', 32, pp_thunk_view_fog_update, 'g' };
