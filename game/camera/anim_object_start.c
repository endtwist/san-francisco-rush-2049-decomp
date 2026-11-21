/*
 * anim_object_start — moves a path-animated object and its collision.
 *
 * Uses the same path animation records as anim_path_reset (a private copy of
 * that function is held here): builds the object matrix from a key quaternion
 * (quat_to_mat3, mat3_transpose), moves and rotates the object's collision
 * (movcoll_translate, movcoll_rotate) and allocates effect nodes
 * (effect_node_alloc) for the per-type callbacks of the table at 0x80117530.
 *
 * ROM: 0x800C1604 (1020 bytes)
 *
 * Native: the object is an AnimObj, its control record an AnimCtl, the scene an AnimScene and the keys AnimKey records (camera_native.h); the
 * table at 0x80117530 is object_models[], the colour table models[], the camera list camera_list_8013C300[] (the objects' addresses) with
 * camera_list.count, the effect node an EffectNode pushed on `freelist`. The original's private copy of anim_path_reset is the converted
 * pp_anim_path_reset (objects/anim_path_reset.c), called directly. The vectors and the matrix the original keeps in its 112-byte frame
 * (a +48, v +60, m +72) are locals; calls that hand them on are NAT_CALLs (nat_stage.h: the registry call under the harness, the direct
 * call in the end state).
 *
 * dc-direct: 0x800C085C=objects/anim_path_reset.c
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef anim_object_start     /* rom_calls.h: the registry call of this function */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat_stage.h"
#include "camera_native.h"

void pp_quat_to_mat3(f32 *mat, const f32 *q, s32 normal);
void (mat3_transpose)(f32 (*a)[3]);
void (movcoll_translate)(s32 id, const f32 *off);
void (movcoll_rotate)(s32 tag, const f32 *origin, const f32 (*m1)[3], const f32 (*m2)[3]);
EffectNode *(effect_node_alloc)(void);
void pp_anim_path_reset(s32 idx, AnimObj *cam);
void anim_object_start(AnimObj *cam);

#define FRAME 112
#define F_A 48     /* the frame's vector at +48 */
#define F_V 60     /* +60 */
#define F_M 72     /* the matrix at +72 */

/* anim_object_start @ 0x800C1604 */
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
    ctl = cam->ctl;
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
                    NAT_CALL(quat_to_mat3(nat_map_n64(cam->m), nat_map_n64(k->rot), 1),
                             pp_quat_to_mat3(cam->m, k->rot, 1));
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
                NAT_CALL(quat_to_mat3(NAT_FRAME_ADDR(FRAME, F_M), nat_map_n64(k0->rot), 1),
                         pp_quat_to_mat3(m, k0->rot, 1),
                         nat_local_f32v(NAT_FRAME_ADDR(FRAME, F_M), m, 9));
                NAT_STAGE_F32V(NAT_FRAME_ADDR(FRAME, F_M), m, 9);
                NAT_CALL(mat3_transpose(NAT_FRAME_ADDR(FRAME, F_M)),
                         (mat3_transpose)((f32 (*)[3])m),
                         nat_local_f32v(NAT_FRAME_ADDR(FRAME, F_M), m, 9));
                v[0] = cam->pos[0] - a[0];
                v[1] = cam->pos[1] - a[1];
                v[2] = cam->pos[2] - a[2];
                NAT_STAGE_F32V(NAT_FRAME_ADDR(FRAME, F_V), v, 3);
                NAT_CALL(movcoll_translate((s32)s->id, NAT_FRAME_ADDR(FRAME, F_V)),
                         (movcoll_translate)((s32)s->id, v));
                NAT_STAGE_F32V(NAT_FRAME_ADDR(FRAME, F_M), m, 9);
                NAT_CALL(movcoll_rotate((s32)s->id, nat_map_n64(cam->pos), NAT_FRAME_ADDR(FRAME, F_M), nat_map_n64(cam->m)),
                         (movcoll_rotate)((s32)s->id, cam->pos, (const f32 (*)[3])m, (const f32 (*)[3])cam->m));
            }
        } else {
            if (sc->flags & 32) {
                camera_list_8013C300[nat_idx(camera_list.count, 30)].camera = nat_map_n64(cam);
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
                    i = sc->count;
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
                    models[nat_idx(cam->slot, 600)].id = texframes[nat_idx(349, 386)].tex_id_0;
            }
            {
                u32 node_addr = 0;

                NAT_CALL(node_addr = (u32)effect_node_alloc(),
                         node = (effect_node_alloc)(),
                         node = node_addr ? (EffectNode *)nat_ptr(node_addr) : NULL);
            }
            if (node != NULL) {
                node->count = 0;
                node->unk_14 = tbl->animation;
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

PPRet pp_thunk_anim_object_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    anim_object_start((AnimObj *)nat_obj_at(NAT_SID_AnimObj, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_anim_object_start = { "anim_object_start", 0x800C1604u, "i", 'v', 32, pp_thunk_anim_object_start, 'g' };
