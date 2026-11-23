/*
 * anim_path_reset — moves an animated path object to key idx.
 *
 * The object's animation record (+108) points at its path header. The record's
 * direction halfword (+14) becomes 8 (reverse) when the path is ping-pong and
 * idx is the last key, else 4. It stores the key index, zeroes time and speed,
 * and copies the key position to the object position and the record's previous
 * position. Path flag bits 0xC0 set bit 0x100 and make this record the current
 * one; bits 0x5000 set 0x400. The object matrix is rebuilt from the key
 * quaternion, a transposed copy is kept in the record, and the matrix rows are
 * scaled by the key scale.
 *
 * ROM: 0x800C085C (612 bytes)
 *
 * Native: the object is an AnimObj (matrix, position, control record), the control record an AnimCtl, the path header an AnimScene and
 * the keys AnimKey records of the scene's key array (anim_key: the keys of one array are made at their addresses, 68 bytes apart, the way the
 * sound nodes of snd_node_slot are). The three matrix operations are direct calls on the members.
 *
 * dc-direct: 0x8008D6B0=math/mat3_copy.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void (mat3_copy)(const f32 *src, f32 *dst);
void mat3_transpose(f32 (*a)[3]);
void pp_quat_to_mat3(f32 *mat, const f32 *q, s32 normal);

#define ANIM_KEY_N64_SIZE 68u

void pp_anim_path_reset(s32 idx, AnimObj *cam);

/* The key `idx` of the scene's key array. The original reads the key count only for a ping-pong scene (flag 1), so the index is not tested
 * against it here (a recorded image holds the count only when the original read it); an address outside the console memory or over another object is a
 * fault of nat_obj_at. */
static const AnimKey *anim_key(const AnimScene *scene, s16 idx)
{
    return (const AnimKey *)nat_obj_at(NAT_SID_AnimKey, nat_map_n64(scene->keys) + (u32)idx * ANIM_KEY_N64_SIZE);
}

/* anim_path_reset @ 0x800C085C */
void pp_anim_path_reset(s32 idx, AnimObj *cam)
{
    AnimCtl *ctl = cam->ctl;
    AnimScene *scene = ctl->scene;
    const AnimKey *key;
    s32 i;

    if ((scene->flags & 1) && idx >= scene->count - 1)
        ctl->mode = 8;
    else
        ctl->mode = 4;
    ctl->idx = (s16)idx;
    ctl->t = 0.0f;
    ctl->f10 = 0.0f;
    key = anim_key(scene, ctl->idx);
    cam->pos[0] = key->pos[0];
    cam->pos[1] = key->pos[1];
    cam->pos[2] = key->pos[2];
    ctl->look[0] = key->pos[0];
    ctl->look[1] = key->pos[1];
    ctl->look[2] = key->pos[2];
    if (scene->flags & 192) {
        scene->flags = scene->flags | 256;
        scene->cur = ctl;
    }
    if (scene->flags & 20480)
        scene->flags = scene->flags | 1024;
    pp_quat_to_mat3(cam->m, key->rot, 1);
    (mat3_copy)(cam->m, ctl->mat);
    mat3_transpose((f32 (*)[3])ctl->mat);
    for (i = 0; i < 3; i++) {
        cam->m[0 * 3 + i] = key->scale[0] * cam->m[0 * 3 + i];
        cam->m[1 * 3 + i] = key->scale[1] * cam->m[1 * 3 + i];
        cam->m[2 * 3 + i] = key->scale[2] * cam->m[2 * 3 + i];
    }
}

PPRet pp_thunk_anim_path_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_path_reset((s32)a[0].v.i, (AnimObj *)nat_obj_at(NAT_SID_AnimObj, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_anim_path_reset = { "anim_path_reset", 0x800C085Cu, "ii", 'v', 32, pp_thunk_anim_path_reset, 'g' };
