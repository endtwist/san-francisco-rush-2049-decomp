/*
 * fe10_attract — the keyframe animation task of animated scene objects.
 *
 * anim_object_update (0x800C0AC0) is the per-object task reached on the title and attract state (8) through the object task list; its effect node links to the animated object (a record of the level-object pool, AnimObj),
 * whose type is a 0x30-byte record of object_models. It advances the object's animation state each frame by the frame time: it steps through the keys of the animation scene (each key has a position, a spin axis,
 * a scale, a rotation, a speed and a duration, plus flags for stopping, reversing and sounds), interpolates the key's scale, position step and rotation, handles backward and forward play and the linked
 * scene, advances frame-animated types, and updates the object's matrix and position. att_rot (0x800C00E0) applies the rotation of a key and att_pos (0x800C04CC) the position step, rounding each component to 1/32.
 *
 * ROM: 0x800C0AC0 (2876 bytes)  anim_object_update
 * ROM: 0x800C00E0 (436 bytes)  att_rot
 * ROM: 0x800C04CC (860 bytes)  att_pos
 *
 * Native: the object is an AnimObj, its control record an AnimCtl, the scene an AnimScene and the keys AnimKey records (camera_native.h); the sound, collision-body, effect-node and scene-node callees are called
 * directly (under the harness NAT_CALL replays the recorded registry call with the N64 operands of the original, locals at the address their slot had in its frame). The names of the scene and key flags are
 * proposals taken from what the code does with them. pool_node_remove still takes the pool and node by their link words (nat_links.h shadows, no typed pool in the model): it stays a registry call.
 */
#include "pp_rt.h"
#include <math.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "camera/camera_native.h"
#include "rom_calls.h"

#undef att_rot
#undef att_pos

/* AnimScene.flags */
#define SCENE_PING_PONG      0x1u       /* play forward, then backward */
#define SCENE_LOOP           0x2u       /* after the last key continue at the first */
#define SCENE_COLLISION_BODY 0x20u      /* the scene moves a collision body (AnimScene.id is its tag) */
#define SCENE_LINKED         0x40u      /* run together with the linked scene (AnimScene.linked) */
#define SCENE_STOP_AT_ENDS   0x80u      /* halt at an end instead of turning around */
#define SCENE_HALTED         0x100u
#define SCENE_PARTNER_DONE   0x200u     /* the partner reached its end (the link handshake) */
#define SCENE_ARMED          0x400u     /* the partner reached its end and was started again */
#define SCENE_TOGGLES        0x1000u    /* reverses the partner's direction on each handshake */
#define SCENE_FOLLOWS_PEER   0x2000u    /* takes its colour state from the linked scene's end */
#define SCENE_FOLLOWER       0x4000u    /* is driven by a leader scene: no restart, reversal on hold */
#define SCENE_KEEP_COLOUR    0x8000u    /* the object's model colour is not changed */
#define SCENE_STATE_A        0x100000u  /* colour state A (the object shows frame texture 348) */
#define SCENE_STATE_B        0x200000u  /* colour state B (the object shows frame texture 349) */

/* AnimKey.key_flags */
#define KEY_NO_MOVE      0x2        /* no position step on this key */
#define KEY_KEEP_ROT     0x4        /* with KEEP_SCALE: no rotation step */
#define KEY_SPEED_STEP   0x10000008 /* the position step follows the key's speed linearly */
#define KEY_KEEP_SCALE   0x10       /* no scale interpolation */
#define KEY_SNAP_ROT     0x20       /* take the key's rotation whole, no slerp */
#define KEY_HALT         0x40       /* arriving at this key halts the scene */

/* AnimCtl.mode */
#define MODE_FORWARD 0x4u
#define MODE_REVERSE 0x8u

#define TEXFRAME_STATE_A 348        /* frame textures the colour states show (SCENE_STATE_A / SCENE_STATE_B) */
#define TEXFRAME_STATE_B 349
#define TAG_FRAME_ANIM_SLOW 0x169   /* object types (ObjectModel.shape) whose frame animation has its own step time */
#define TAG_FRAME_ANIM_TIMED 0x16D
#define POOL_LEVEL_OBJECTS 0x80143FC8u

extern void pp_anim_object_sound_start_a(LevelObject *o);   /* objects/anim_object_sound_start_a.c */
extern void pp_anim_object_sound_start_b(LevelObject *o);   /* objects/anim_object_sound_start_b.c */
extern void pp_anim_object_sound_update(LevelObject *o);    /* objects/anim_object_sound_update.c */
extern void pp_movcoll_restore_tag(s32 tag);                /* audio/movcoll_restore_tag.c */
extern void pp_anim_path_reset(s32 idx, AnimObj *cam);      /* objects/anim_path_reset.c */
extern void (effect_node_free)(EffectNode *node, s32 unlink);   /* objects/effect_node_free.c */
extern void (scene_node_free)(s16 index, s32 free_children, s32 free_siblings);   /* render/scene_node_free.c */
extern void pp_quat_to_mat3(f32 *mat, const f32 *q, s32 normal);   /* math/quat_to_mat3.c */
extern void pp_quat_slerp(f32 frac, const f32 *q1, const f32 *q2, f32 *qr);   /* math/quat_slerp.c */
extern void (movcoll_rotate)(s32 tag, const f32 *origin, const f32 (*m1)[3], const f32 (*m2)[3]);   /* physics/movcoll_rotate.c */
extern void (movcoll_translate)(s32 id, const f32 *off);   /* physics/movcoll_translate.c */
extern void (movcoll_body_set)(s32 index, const f32 *vel, const f32 *pos, const f32 *mat);   /* physics/movcoll_body_set.c */

void att_rot(AnimObj *e);
void att_pos(AnimObj *e);
void anim_object_update(EffectNode *task, s32 flag);

/* the sound routines work on the same pool record as a LevelObject */
static LevelObject *sound_object(AnimObj *e)
{
    return (LevelObject *)nat_ptr(nat_map_n64(e));
}

static void sound_start_a(AnimObj *e)
{
    NAT_CALL(anim_object_sound_start_a(nat_map_n64(e)), pp_anim_object_sound_start_a(sound_object(e)));
}

static void sound_start_b(AnimObj *e)
{
    NAT_CALL(anim_object_sound_start_b(nat_map_n64(e)), pp_anim_object_sound_start_b(sound_object(e)));
}

static void path_reset_first(AnimObj *e)
{
    NAT_CALL(anim_path_reset(0, nat_map_n64(e)), pp_anim_path_reset(0, e));
}

/* the progress through the current key: t is the time into it (counted from its end while playing backward), dur its duration */
static void key_progress(const AnimCtl *st, const AnimKey *key, f32 *t, f32 *dur)
{
    if (st->mode & MODE_REVERSE) {
        *dur = key->duration;
        *t = *dur - st->t;
    } else {
        *t = st->t;
        *dur = key->duration;
    }
}

/* squared distance from the object to the first player's car decides whether a collision-body step is made: in mode 5 only within `limit` */
static int body_near(const AnimObj *e, f32 limit)
{
    f32 dx, dy, dz, xy, r2;

    if (game_mode != 5)
        return 1;
    dx = e->pos[0] - game_car[0].pos[0];
    dy = e->pos[1] - game_car[0].pos[1];
    dz = e->pos[2] - game_car[0].pos[2];
    xy = dx * dx + dy * dy;
    r2 = dz * dz + xy;
    return !(limit < r2);
}

/* the object's model takes the frame texture `frame` as its colour */
static void colour(const AnimObj *e, s32 frame)
{
    u16 v = NAT_AT(texframes, frame).tex_id_0;
    s32 slot = e->slot;

    NAT_AT(models, slot).id = v;
}

/* the control record turned around: from direction `from` to `to`, time mirrored on its key */
static void turn(AnimCtl *st, const AnimScene *d, u32 from, u32 to)
{
    u16 f = st->mode;
    s32 k = st->idx;
    f32 dur;

    st->mode = (u16)((f & ~from) | to);
    dur = anim_scene_key(d, k)->duration;
    st->t = dur - st->t;
}

/* the linked-scene handshake (scene flag 0x40 set); returns 1 when the update is done */
static int att_ctrl(AnimObj *e, AnimCtl *st, AnimScene *d)
{
    u32 f = (u32)d->flags;
    AnimScene *d2;

    if (f & SCENE_FOLLOWER) {
        if (!(f & SCENE_PARTNER_DONE)) {
            if (f & SCENE_ARMED)
                return 0;
            if (st->mode & MODE_FORWARD) {
                turn(st, d, MODE_FORWARD, MODE_REVERSE);
                f = (u32)d->flags;
            }
            if (f & SCENE_HALTED) {
                sound_start_a(e);
                f = (u32)d->flags;
            }
            d->flags = (s32)(f & ~SCENE_HALTED);
            return 0;
        }
        if (f & SCENE_ARMED) {
            d->flags = (s32)(f & ~(SCENE_ARMED | SCENE_HALTED));
            sound_start_a(e);
            f = (u32)d->flags;
        }
        d->flags = (s32)(f & ~SCENE_PARTNER_DONE);
        return 0;
    }
    if ((f & SCENE_FOLLOWS_PEER) && (f & SCENE_STATE_A)) {
        d2 = d->linked;
        if ((u32)d2->flags & SCENE_HALTED) {
            f &= ~SCENE_STATE_A;
            f |= SCENE_STATE_B | SCENE_ARMED;
            d->flags = (s32)f;
            if (!(f & SCENE_KEEP_COLOUR))
                colour(e, TEXFRAME_STATE_B);
            sound_start_b(e);
            return 1;
        }
    }
    if (!(f & SCENE_ARMED))
        return 0;
    if (!(f & SCENE_PARTNER_DONE))
        return 0;
    d2 = d->linked;
    if ((u32)d2->flags & SCENE_HALTED) {
        d2->flags = (s32)((u32)d2->flags & ~SCENE_HALTED);
        f = (u32)d->flags;
    } else if (f & SCENE_TOGGLES) {
        AnimCtl *s2 = d2->cur;

        if (s2->mode & MODE_REVERSE)
            turn(s2, d2, MODE_REVERSE, MODE_FORWARD);
        else
            turn(s2, d2, MODE_FORWARD, MODE_REVERSE);
        f = (u32)d->flags;
    }
    f &= ~(SCENE_HALTED | SCENE_PARTNER_DONE | SCENE_ARMED);
    d->flags = (s32)f;
    if (f & SCENE_TOGGLES) {
        if (f & SCENE_STATE_B) {
            f &= ~SCENE_STATE_B;
            f |= SCENE_STATE_A;
            d->flags = (s32)f;
            if (!(f & SCENE_KEEP_COLOUR))
                colour(e, TEXFRAME_STATE_A);
            sound_start_a(e);
        } else {
            f &= ~SCENE_STATE_A;
            f |= SCENE_STATE_B;
            d->flags = (s32)f;
            if (!(f & SCENE_KEEP_COLOUR))
                colour(e, TEXFRAME_STATE_B);
            sound_start_b(e);
        }
    } else if (f & SCENE_STATE_B) {
        f &= ~SCENE_STATE_B;
        f |= SCENE_STATE_A;
        d->flags = (s32)f;
        if (!(f & SCENE_KEEP_COLOUR))
            colour(e, TEXFRAME_STATE_A);
        sound_start_a(e);
    }
    return 0;
}

/* the key sound of a scene that moves a collision body */
static void att_sound(const AnimScene *d)
{
    if ((u32)d->flags & SCENE_COLLISION_BODY)
        NAT_CALL(movcoll_restore_tag((s32)d->id), pp_movcoll_restore_tag((s32)d->id));
}

/* the key steps of one frame; returns the current key */
static const AnimKey *att_keys(AnimObj *e, AnimCtl *st, AnimScene *d)
{
    s32 k;
    int stop = 0;
    const AnimKey *kr;
    f32 t;

    st->t = st->t + tick_dt;
    k = st->idx;
    kr = anim_scene_key(d, k);
    t = st->t;
    for (;;) {
        f32 dur = kr->duration;
        u16 sf;

        if (!(dur <= t))
            break;
        sf = st->mode;
        st->t = t - dur;
        if (sf & MODE_REVERSE) {
            if (k != 0) {
                st->idx = (s16)(k - 1);
            } else {
                u32 f = (u32)d->flags;

                if (f & SCENE_FOLLOWER) {
                    path_reset_first(e);
                    stop = 1;
                    sound_start_b(e);
                } else {
                    st->mode = (u16)((sf & ~MODE_REVERSE) | MODE_FORWARD);
                    if ((u32)d->flags & SCENE_STOP_AT_ENDS) {
                        d->flags = (s32)((u32)d->flags | SCENE_HALTED);
                        stop = 1;
                        st->t = 0.0f;
                    }
                }
                att_sound(d);
            }
        } else if (d->count == k + 1) {
            if ((u32)d->flags & SCENE_STOP_AT_ENDS) {
                st->mode = (u16)((sf & ~MODE_FORWARD) | MODE_REVERSE);
                st->idx = (s16)(k - 1);
            } else {
                st->idx = 0;
                att_sound(d);
            }
        } else {
            st->idx = (s16)(k + 1);
            k = st->idx;
            if (anim_scene_key(d, k)->key_flags & KEY_HALT) {
                stop = 1;
                d->flags = (s32)((u32)d->flags | SCENE_HALTED);
                st->t = 0.0f;
            } else if (d->count == k + 1) {
                u32 f = (u32)d->flags;

                if (f & SCENE_PING_PONG) {
                    u16 s = st->mode;

                    st->mode = (u16)((s & ~MODE_FORWARD) | MODE_REVERSE);
                    st->idx = (s16)(k - 1);
                } else if (f & SCENE_FOLLOWER) {
                    u16 s = st->mode;

                    st->mode = (u16)((s & ~MODE_FORWARD) | MODE_REVERSE);
                    st->idx = (s16)(k - 1);
                    st->t = 0.0f;
                    d->flags = (s32)((u32)d->flags | SCENE_HALTED);
                } else if (!(f & SCENE_LOOP)) {
                    path_reset_first(e);
                    att_sound(d);
                }
            }
        }
        k = st->idx;
        kr = anim_scene_key(d, k);
        if (stop)
            break;
        t = st->t;
    }
    return kr;
}

/* 0x800C00E0: the rotation step */
void att_rot(AnimObj *e)
{
    AnimCtl *st = e->ctl;
    AnimScene *d = st->scene;
    s32 k = st->idx;
    const AnimKey *kr = anim_scene_key(d, k);
    int whole = (kr->key_flags & KEY_SNAP_ROT) != 0;
    f32 t = 0.0f, dur = 0.0f;

    if (!whole) {
        key_progress(st, kr, &t, &dur);
        whole = dur == 0.0f;
    }
    if (whole) {
        NAT_CALL(quat_to_mat3(nat_map_n64(e->m), nat_map_n64(kr->rot), 1), pp_quat_to_mat3(e->m, kr->rot, 1));
    } else {
        f32 q[4];
        s32 n = k + 1;

        if (!(n < d->count) && ((u32)d->flags & SCENE_LOOP))
            n = 0;
        NAT_CALL(quat_slerp(t / dur, nat_map_n64(kr->rot), nat_map_n64(anim_scene_key(d, n)->rot), NAT_FRAME_ADDR(0x60, 0x50)),
                 pp_quat_slerp(t / dur, kr->rot, anim_scene_key(d, n)->rot, q),
                 nat_local_f32v(NAT_FRAME_ADDR(0x60, 0x50), q, 4));
        NAT_STAGE_F32V(NAT_FRAME_ADDR(0x60, 0x50), q, 4);
        NAT_CALL(quat_to_mat3(nat_map_n64(e->m), NAT_FRAME_ADDR(0x60, 0x50), 1), pp_quat_to_mat3(e->m, q, 1));
    }
    if (!((u32)d->flags & SCENE_COLLISION_BODY))
        return;
    if (body_near(e, sfxdist2_a))
        NAT_CALL(movcoll_rotate((s32)d->id, nat_map_n64(e->pos), nat_map_n64(st->mat), nat_map_n64(e->m)),
                 (movcoll_rotate)((s32)d->id, e->pos, (const f32 (*)[3])st->mat, (const f32 (*)[3])e->m));
}

/* 0x800C04CC: the position step */
void att_pos(AnimObj *e)
{
    AnimCtl *st = e->ctl;
    AnimScene *d = st->scene;
    s32 k = st->idx;
    s32 cnt = d->count;
    const AnimKey *kr = anim_scene_key(d, k);
    f32 sp, t, dur;
    f32 w[3];
    f32 r;
    s32 i;

    if (!(k < cnt - 1)) {
        u32 f = (u32)d->flags;

        if (!(f & SCENE_LOOP) && (f & SCENE_STOP_AT_ENDS))
            return;
    }
    if (kr->key_flags & KEY_SPEED_STEP) {
        key_progress(st, kr, &t, &dur);
        sp = kr->speed * (t / dur);
    } else {
        s32 n = k + 1;
        f32 v0, v1, dv, acc;

        if (!(n < cnt) && ((u32)d->flags & SCENE_LOOP))
            n = 0;
        v0 = kr->f3c;
        v1 = anim_scene_key(d, n)->f3c;
        dv = v1 - v0;
        key_progress(st, kr, &t, &dur);
        acc = t * t * dv / (dur * 2.0f);
        sp = v0 * t + acc;
    }
    w[0] = kr->dir[0];
    w[1] = kr->dir[1];
    w[2] = kr->dir[2];
    st->look[0] = e->pos[0];
    st->look[1] = e->pos[1];
    st->look[2] = e->pos[2];
    w[0] = w[0] * sp;
    w[1] = w[1] * sp;
    w[2] = w[2] * sp;
    for (i = 0; i < 3; i++)
        w[i] = (f32)pp_f2i_s32(w[i] * 32.0f) * 0.03125f;
    e->pos[0] = w[0] + kr->pos[0];
    e->pos[1] = w[1] + kr->pos[1];
    e->pos[2] = w[2] + kr->pos[2];
    w[0] = e->pos[0] - st->look[0];
    w[1] = e->pos[1] - st->look[1];
    w[2] = e->pos[2] - st->look[2];
    r = sqrtf(w[2] * w[2] + (w[0] * w[0] + w[1] * w[1]));
    st->f10 = r / tick_dt;
    if (!((u32)d->flags & SCENE_COLLISION_BODY))
        return;
    if (body_near(e, sfxdist2_b)) {
        NAT_STAGE_F32V(NAT_FRAME_ADDR(0x80, 0x74), w, 3);
        NAT_CALL(movcoll_translate((s32)d->id, NAT_FRAME_ADDR(0x80, 0x74)), (movcoll_translate)((s32)d->id, w));
    }
}

/* the animated object of an effect node */
static AnimObj *task_object(const EffectNode *task)
{
    return (AnimObj *)nat_obj_at(NAT_SID_AnimObj, nat_map_n64(task->link));
}

/* 0x800C0AC0: the animation task (the effect node, and a flag: 0 frees the node) */
void anim_object_update(EffectNode *task, s32 flag)
{
    AnimObj *e;
    AnimCtl *st;
    AnimScene *d;
    const AnimKey *kr;
    const ObjectModel *model;
    u32 kf;
    int moved = 0;
    u32 gs;

    if ((s16)flag == 0) {
        NAT_CALL(effect_node_free(nat_map_n64(task), 1), (effect_node_free)(task, 1));
        return;
    }
    gs = gstate;
    if (!(gs & 0x7C0000u) && !(gs & 8))
        return;
    if (walk_disable != 0)
        return;
    e = task_object(task);
    st = e->ctl;
    d = st->scene;
    if (((u32)d->flags & SCENE_LINKED) && att_ctrl(e, st, d))
        return;
    if ((u32)d->flags & SCENE_HALTED)
        return;
    kr = att_keys(e, st, d);
    kf = (u32)kr->key_flags;
    if (!(kf & KEY_NO_MOVE)) {
        att_pos(e);
        moved = 1;
        kf = (u32)anim_scene_key(d, st->idx)->key_flags;
    }
    if (!(kf & KEY_KEEP_SCALE) || !(kf & KEY_KEEP_ROT)) {
        moved = 1;
        att_rot(e);
    }
    if (moved) {
        if ((u32)d->flags & SCENE_HALTED)
            sound_start_b(e);
        else
            NAT_CALL(anim_object_sound_update(nat_map_n64(e)), pp_anim_object_sound_update(sound_object(e)));
    } else {
        sound_start_b(e);
    }
    model = &NAT_AT(object_models, e->tbl);
    if (model->shape != -1) {
        f32 tm = task->value - tick_dt;
        s32 c;
        s32 fr;

        task->value = tm;
        if (!(tm <= 0.0f))
            return;
        if (model->shape == TAG_FRAME_ANIM_SLOW)
            task->value = 0.25f;
        else if (model->shape == TAG_FRAME_ANIM_TIMED)
            task->value = textimer_b;
        c = task->count + 1;                  /* not truncated: compared as the register */
        task->count = (s16)c;
        if (!(c < e->s5a)) {
            task->count = 0;
            c = 0;
        }
        fr = (s16)(e->frame_first + c);
        if (fr != e->frame) {
            u16 cw = NAT_AT(texframes, fr).tex_id_0;

            if (!((u32)d->flags & SCENE_KEEP_COLOUR))
                NAT_AT(models, e->slot).id = cw;
            e->frame = (s16)fr;
        }
    }
    if (model->kind == 4) {
        f32 v[3];
        s32 i;

        for (i = 0; i < 3; i++) {
            f32 s = st->f10;
            f32 ax = anim_scene_key(d, st->idx)->dir[i];

            if (st->mode & MODE_REVERSE)
                v[i] = ax * -s;
            else
                v[i] = ax * s;
        }
        NAT_STAGE_F32V(NAT_FRAME_ADDR(0xF8, 0xC0), v, 3);
        NAT_CALL(movcoll_body_set((s32)e->index, NAT_FRAME_ADDR(0xF8, 0xC0), nat_map_n64(e->pos), nat_map_n64(e->m)),
                 (movcoll_body_set)((s32)e->index, v, e->pos, e->m));
    }
    kr = anim_scene_key(d, st->idx);
    if (!(kr->key_flags & KEY_KEEP_SCALE)) {
        s32 k = st->idx;
        s32 n = k + 1;
        f32 t, dur, q;
        f32 sc[3];
        s32 i, j;

        if (!(n < d->count))
            n = 0;
        key_progress(st, kr, &t, &dur);
        q = t / dur;
        for (i = 0; i < 3; i++) {
            f32 a = anim_scene_key(d, st->idx)->scale[i];
            f32 b = anim_scene_key(d, n)->scale[i];

            sc[i] = (b - a) * q + a;
        }
        for (j = 0; j < 3; j++) {
            e->m[j] = e->m[j] * sc[0];
            e->m[3 + j] = e->m[3 + j] * sc[1];
            e->m[6 + j] = e->m[6 + j] * sc[2];
        }
    }
    if (e->flags & 2)
        return;
    if (!((u32)d->flags & SCENE_KEEP_COLOUR))
        NAT_CALL(scene_node_free((s32)e->slot, 0, 0), (scene_node_free)(e->slot, 0, 0));
    pool_node_remove(POOL_LEVEL_OBJECTS, nat_map_n64(e));
    NAT_CALL(effect_node_free(nat_map_n64(task), 1), (effect_node_free)(task, 1));
}

PPRet pp_thunk_anim_object_update(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    anim_object_update((EffectNode *)nat_ptr(a[0].v.i), (s32)a[1].v.i);
    return r;
}

PPRet pp_thunk_att_rot(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    att_rot((AnimObj *)nat_obj_at(NAT_SID_AnimObj, a[0].v.i));
    return r;
}

PPRet pp_thunk_att_pos(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    att_pos((AnimObj *)nat_obj_at(NAT_SID_AnimObj, a[0].v.i));
    return r;
}

static const PPPortInfo at_800C0AC0 = { "anim_object_update", 0x800C0AC0u, "ii", 'v', 32, pp_thunk_anim_object_update, 'h' };
static const PPPortInfo at_800C00E0 = { "att_rot", 0x800C00E0u, "i", 'v', 32, pp_thunk_att_rot, 'h' };
static const PPPortInfo at_800C04CC = { "att_pos", 0x800C04CCu, "i", 'v', 32, pp_thunk_att_pos, 'h' };
/* The one port of these three addresses. The frame counter of the task is not truncated to 16 bits before the comparison with the frame count (the ROM computes the next frame as 32 bits and compares it
 * with slt, so a task counter and frame count of 0x7FFF reset the counter and leave the colour table alone). */
const PPPortInfo *const fe10_attract_entries[] = { &at_800C0AC0, &at_800C00E0, &at_800C04CC, NULL };
