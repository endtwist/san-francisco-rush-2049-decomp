/*
 * anim_object_sound_start_a — (re)starts the first positioned voice of a scene object.
 *
 * Releases the object's voice handle (+96), then looks up its table entry
 * (48 bytes at 0x80117530, index at +16). If the entry's first track id (+28)
 * is not -1 it starts a positioned voice at the object position and stores the
 * handle, otherwise it stores -1. The state byte (+100) becomes 0.
 * camera_track_entry starts the voice with voice_play_3d, but returns -1 when
 * sound is disabled (byte 0x8010FFC0 is 0) or the id is -1.
 *
 * ROM: 0x800BF394 (200 bytes)  anim_object_sound_start_a
 * ROM: none (C helper)  camera_track_entry
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_level_obj.h"

void pp_anim_object_sound_start_a(LevelObject *o);
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
void pp_voice_release(s32 h);

/* camera_track_entry (a C helper of the ROM, no address): starts the positioned voice of track `id` at the object's position, or gives
 * -1 when sound is off or the track is -1. */
static s32 camera_track_entry(LevelObject *o, f32 volume, s32 id, s32 value)
{
    if (sfx_enable.enabled == 0)
        return -1;
    if (id == -1)
        return -1;
    return pp_voice_play_3d(o->pos, 0, volume, 0.0f, 1.0f, 0.0f, (u32)id, 0, (u32)value, 128);
}

/* anim_object_sound_start_a @ 0x800BF394: o is an entry of the level-object pool (level_objects), its table entry the object model. */
void pp_anim_object_sound_start_a(LevelObject *o)
{
    ObjectModel *m;

    pp_voice_release(o->handle);
    m = &NAT_AT(object_models, o->model);
    if (m->trackA != -1)
        o->handle = camera_track_entry(o, m->voice_volume, m->trackA, m->voice_value);
    else
        o->handle = -1;
    o->state = 0;
}

PPRet pp_thunk_anim_object_sound_start_a(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_object_sound_start_a(level_object_at(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_anim_object_sound_start_a = { "anim_object_sound_start_a", 0x800BF394u, "i", 'v', 32, pp_thunk_anim_object_sound_start_a, 'g' };
