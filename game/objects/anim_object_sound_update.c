/*
 * anim_object_sound_update — per-frame update of a scene object's positioned voice.
 *
 * The state byte at obj+0x64 selects the case. State 1 repositions the voice
 * (handle at +0x60) at the object position; the volume and pitch factors
 * depend on the table entry's mode (48-byte entries at 0x80117530): mode 1
 * blends by the ratio of two values read from +0x6C (+0x10 over +0x14), mode
 * 0x12 and 0x61 use fixed factors, others use 0.75 * f + 0.25. State 2 calls
 * anim_object_sound_start_a. Otherwise, once the old voice has stopped playing, it
 * releases it and starts the entry's looping voice (track at +0x20) when sound
 * is enabled, repositioning it when the entry's mode is 1, and sets state 1.
 * The object arrives in $s0 and $s1 is left at 1, as in the ROM.
 *
 * ROM: 0x800BF45C (796 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_level_obj.h"
s32 pp_voice_is_playing(s32 h);
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
void pp_voice_position_set(s32 h, const f32 *p, s32 unused, f32 a, f32 b);
void pp_voice_release(s32 h);
void pp_anim_object_sound_start_a(LevelObject *o);

void pp_anim_object_sound_update(LevelObject *o);

/* The voice is moved to the object's position. */
static void voice_clip(s32 handle, LevelObject *o, f32 level, f32 style)
{
    pp_voice_position_set(handle, o->pos, 0, level, style);
}

/* anim_object_sound_update @ 0x800BF45C: o is an entry of the level-object pool; ctrl is its animation control record. */
void pp_anim_object_sound_update(LevelObject *o)
{
    ObjectModel *m;
    s32 h;
    s32 mode;
    s32 id;
    f32 vol = 0.0f;
    f32 pitch = 1.0f;
    s32 handle;

    if (o->state == 1) {
        f32 blend = 1.0f;

        h = o->handle;
        if (h == -1)
            return;
        mode = (s32)NAT_AT(object_models, o->model).loop_track;
        if (mode == 1) {
            const AnimCtl *c = o->ctrl;
            s32 den = pp_cv_s32(c->f14);
            s32 num = pp_cv_s32(c->f10);
            s32 aden, anum;
            f32 r;

            if (den == 0)
                den = num != 0 ? num : 1;
            anum = num < 0 ? -num : num;
            aden = den < 0 ? -den : den;
            r = ((f32)anum / (f32)aden) * 0.5f + 0.5f;
            blend = r < 0.0f ? 0.0f : (1.0f < r ? 1.0f : r);
        }
        if (mode == 0x12)
            voice_clip(h, o, 0.8f, 1.0f);
        else if (mode == 0x61)
            voice_clip(h, o, 1.0f, 0.75f);
        else
            voice_clip(h, o, 0.75f * blend + 0.25f, blend);
        return;
    }
    if (o->state == 2) {
        pp_anim_object_sound_start_a(o);
        return;
    }
    if (pp_voice_is_playing(o->handle) != 0)
        return;
    pp_voice_release(o->handle);
    m = &NAT_AT(object_models, o->model);
    id = (s32)m->loop_track;
    if (id == -1) {
        o->handle = -1;
        o->state = 1;
        return;
    }
    if (sfx_enable.enabled == 0) {
        handle = -1;
    } else {
        handle = pp_voice_play_3d(o->pos, 0, m->voice_volume, vol, pitch, vol, (u32)id, 0, (u32)m->voice_value, 0x80);
    }
    o->handle = handle;
    if ((s32)m->loop_track == 1)
        voice_clip(handle, o, vol, pitch);
    o->state = 1;
}

PPRet pp_thunk_anim_object_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    LevelObject *o = level_object_at(a[0].v.i);

    /* the control record is a heap record the import has not made (the pointer word of the pool entry is a token): make it where the function reads it */
    if (o != NULL && o->state == 1 && o->handle != -1 && o->ctrl != NULL && NAT_AT(object_models, o->model).loop_track == 1)
        o->ctrl = (AnimCtl *)nat_obj_at(NAT_SID_AnimCtl, nat_map_n64(o->ctrl));
    pp_anim_object_sound_update(o);
    return r;
}
const PPPortInfo pp_info_anim_object_sound_update = { "anim_object_sound_update", 0x800BF45Cu, "i", 'v', 32, pp_thunk_anim_object_sound_update, 'o' };
