/*
 * anim_object_start — moves a path-animated object and its collision.
 *
 * Uses the same path animation records as anim_path_reset (called directly): builds the object matrix from a key quaternion (quat_to_mat3,
 * mat3_transpose), moves and rotates the object's collision (movcoll_translate, movcoll_rotate) and allocates an effect node (effect_node_alloc)
 * for the per-type callback of the object model (object_models[]).
 *
 * The object is an AnimObj, its control record an AnimCtl, the scene an AnimScene and the keys AnimKey records (camera_native.h); the colour table
 * is models[], the camera list camera_list_ptrs[] (the objects) with camera_list.count, and the effect node an EffectNode pushed on `freelist`.
 *
 * ROM: 0x800C1604 (1020 bytes)
 *
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat_level_obj.h"
#include "camera_native.h"
#include "native/nat_bounds.h"

void pp_quat_to_mat3(f32 *mat, const f32 *q, s32 normal);
void mat3_transpose(f32 (*a)[3]);
void movcoll_translate(s32 id, const f32 *off);
void movcoll_rotate(s32 tag, const f32 *origin, const f32 (*m1)[3], const f32 (*m2)[3]);
EffectNode *effect_node_alloc(void);
void pp_anim_path_reset(s32 idx, AnimObj *cam);

void anim_object_start(AnimObj *cam)
{
    const ObjectModel *tbl;
    AnimCtl *ctl;
    AnimScene *sc;
    s32 i;
    f32 mx;
    EffectNode *node;

    cam->state = 2;
    tbl = &object_models[nat_idx(cam->tbl, 131)];
    ctl = anim_ctl_of(cam->ctl);
    sc = ctl->scene;
    if (!(cam->flags & 1)) {
        ctl->mode = 0;
        ctl->t = 0.0f;
        if (game_mode == 2 && sc->id > 0) {
            AnimScene *s = ctl->scene;
            s32 j;

            for (j = 0; j < s->count; j++) {
                const AnimKey *k = anim_scene_key(s, j);

                if (k->key_flags & 16777216) {
                    cam->pos[0] = k->pos[0];
                    cam->pos[1] = k->pos[1];
                    cam->pos[2] = k->pos[2];
                    pp_quat_to_mat3(cam->m, k->rot, 1);
                }
            }
            if (s->flags & 32) {
                const AnimKey *k0 = anim_scene_key(s, 0);
                f32 a[3];
                f32 v[3];
                f32 m[9];

                a[0] = k0->pos[0];
                a[1] = k0->pos[1];
                a[2] = k0->pos[2];
                pp_quat_to_mat3(m, k0->rot, 1);
                mat3_transpose((f32 (*)[3])m);
                v[0] = cam->pos[0] - a[0];
                v[1] = cam->pos[1] - a[1];
                v[2] = cam->pos[2] - a[2];
                movcoll_translate((s32)s->id, v);
                movcoll_rotate((s32)s->id, cam->pos, (const f32 (*)[3])m, (const f32 (*)[3])cam->m);
            }
        } else {
            if (sc->flags & 32) {
                /* the 30 entries hold every camera of a venue: camera_list_clear (camera/level_object_pools_init.c) empties the list at each venue
                 * load, an object starts once (flag 1 below; spawned with it clear, physics/venue_object_spawn_node.c:157-159, cleared by no code),
                 * and the objects of flag-32 scenes are those of the spawn keys of such scenes (no model node matches a scene-category descriptor):
                 * 6/8, 10/7, 10/11, 9/5, 12/10, 11/9 (low / high detail) for TRACK1-6, 24 for OBSTACLE1, none in the arenas and stunt venues
                 * (tools/native/venue_counts.py over the venue resources 101-138). */
                NAT_AT(camera_list_ptrs, camera_list.count).camera = cam;
                camera_list.count = camera_list.count + 1;
            }
            mx = 0.0f;
            for (i = 0; i < sc->count; i++) {
                if (mx < anim_scene_key(sc, i)->f3c)
                    mx = anim_scene_key(sc, i)->f3c;
            }
            ctl->f14 = mx;
            for (i = 0; i < sc->count; i++) {
                AnimKey *k = anim_scene_key(sc, i);

                if ((k->key_flags & 1) && !(k->key_flags & 4096)) {
                    pp_anim_path_reset(i, cam);
                    k->key_flags = k->key_flags | 4096;
                    break;
                }
            }
            if (tbl->shape == 361)
                cam->s5a = 4;
            else if (tbl->shape == 365)
                cam->s5a = 20;
            if ((sc->flags & 64) && !(sc->flags & 16384)) {
                sc->flags = sc->flags & ~1048576;
                sc->flags = sc->flags | 2098176;
                if (!(sc->flags & 32768))
                    NAT_AT(models, cam->slot).id = NAT_AT(texframes, 349).res_id;
            }
            node = effect_node_alloc();
            if (node != NULL) {
                node->count = 0;
                node->callback = tbl->animation;
                node->link = cam;
                if (tbl->shape == 361)
                    node->value = 0.25f;
                else if (tbl->shape == 365)
                    node->value = 0.0425f;
                node->next = freelist;
                freelist = node;
            }
        }
        cam->flags = (u8)(cam->flags | 1);
    }
}
