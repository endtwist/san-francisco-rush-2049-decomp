/*
 * camera_scene_dir_get — returns the direction of the camera key with a given scene id.
 *
 * Finds the camera in camera_list_ptrs whose scene id matches and returns its current key direction, scaled. `out` is three floats the caller
 * owns. The list holds camera_list.count AnimObj pointers, each with its AnimCtl, AnimScene and AnimKey records (camera_native.h).
 *
 * ROM: 0x800C1A00 (352 bytes)
 */
#include "native/array_idx.h"
#include "native/types.h"
#include "native/level_obj.h"
#include "camera_native.h"

void camera_scene_dir_get(s32 id, f32 *out)
{
    s32 i;

    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    for (i = 0; i < camera_list.count; i++) {
        const AnimObj *cam = camera_list_ptrs[array_idx(i, 30)].camera;
        const AnimCtl *ctl = anim_ctl_of(cam->ctl);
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
