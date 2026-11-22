/*
 * camera_scene_dir_get — returns the direction of the camera key with a given scene id.
 *
 * Finds the camera in the list at 0x8013C300 whose scene id matches and
 * returns its current key direction, scaled.
 *
 * ROM: 0x800C1A00 (352 bytes)
 *
 * Native: the list is camera_list_8013C300[] (camera_list.count words, each a pointer to an AnimObj), the control record an AnimCtl, the scene an
 * AnimScene and the keys AnimKey records (camera_native.h). `out` is three floats the caller owns: a pointer to a local in the end state,
 * the address of the caller's frame vector under the harness (the thunk writes the result back).
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat_thunk.h"
#include "camera_native.h"

void camera_scene_dir_get(s32 id, f32 *out);

/* camera_scene_dir_get @ 0x800C1A00 */
void camera_scene_dir_get(s32 id, f32 *out)
{
    s32 i;

    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    for (i = 0; i < camera_list.count; i++) {
        const AnimObj *cam = camera_list_8013C300[nat_idx(i, 30)].camera;
        const AnimCtl *ctl = cam->ctl;
        const AnimScene *sc = ctl->scene;

        if (id == sc->id) {
            const AnimKey *key = anim_scene_key(sc, ctl->idx);

            if (ctl->mode & 8) {
                out[0] = key->dir[0] * -ctl->f10;
                out[1] = key->dir[1] * -ctl->f10;
                out[2] = key->dir[2] * -ctl->f10;
                return;
            }
            out[0] = key->dir[0] * ctl->f10;
            out[1] = key->dir[1] * ctl->f10;
            out[2] = key->dir[2] * ctl->f10;
            return;
        }
    }
}

PPRet pp_thunk_camera_scene_dir_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 v[3];
    u32 out = a[1].v.i;
    s32 i;

    /* the camera objects are heap objects: an imported state leaves a pointer to each as a token, the harness makes the object */
    for (i = 0; i < camera_list.count; i++) {
        AnimObj *cam = camera_list_8013C300[nat_idx(i, 30)].camera;

        if (cam && nat_is_token(cam))
            camera_list_8013C300[nat_idx(i, 30)].camera = (AnimObj *)nat_obj_at(NAT_SID_AnimObj, nat_map_n64(cam));
    }
    camera_scene_dir_get((s32)a[0].v.i, v);
    nt_wrf(out + 0, v[0]);
    nt_wrf(out + 4, v[1]);
    nt_wrf(out + 8, v[2]);
    return r;
}
const PPPortInfo pp_info_camera_scene_dir_get = { "camera_scene_dir_get", 0x800C1A00u, "ii", 'v', 32, pp_thunk_camera_scene_dir_get, 'g' };
