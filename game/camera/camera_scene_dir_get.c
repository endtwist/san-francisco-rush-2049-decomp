/*
 * camera_scene_dir_get — returns the direction of the camera key with a given scene id.
 *
 * Finds the camera in the list at 0x8013C300 whose scene id matches and
 * returns its current key direction, scaled.
 *
 * ROM: 0x800C1A00 (352 bytes)
 *
 * Native: the list is camera_list_ptrs[] (camera_list.count words, each a pointer to an AnimObj), the control record an AnimCtl, the scene an
 * AnimScene and the keys AnimKey records (camera_native.h). `out` is three floats the caller owns: a pointer to a local in the end state,
 * the address of the caller's frame vector under the harness (the thunk writes the result back).
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "camera_native.h"

void camera_scene_dir_get(s32 id, f32 *out)
{
    s32 i;

    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    for (i = 0; i < camera_list.count; i++) {
        const AnimObj *cam = camera_list_ptrs[nat_idx(i, 30)].camera;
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
