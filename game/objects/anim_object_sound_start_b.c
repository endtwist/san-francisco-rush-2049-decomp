/*
 * anim_object_sound_start_b — switches a scene object to its second positioned voice.
 *
 * Unless the state byte (+100) is already 2, or it is 0 with the current voice
 * still playing, it releases the voice handle (+96) and starts the second track
 * id (+36) of the object's table entry at the object position (stored as -1 if
 * the id is -1), then sets the state to 2. camera_track_entry is the same
 * voice_play_3d wrapper used by anim_object_sound_start_a.
 *
 * ROM: 0x800BF1C8 (240 bytes)  anim_object_sound_start_b
 * ROM: none (C helper)  camera_track_entry
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_level_obj.h"
s32 pp_voice_is_playing(s32 h);

void pp_anim_object_sound_start_b(LevelObject *o);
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

/* anim_object_sound_start_b @ 0x800BF1C8 */
void pp_anim_object_sound_start_b(LevelObject *o)
{
    ObjectModel *m;

    if (o->state != 2 && (o->state != 0 || pp_voice_is_playing(o->handle) == 0)) {
        pp_voice_release(o->handle);
        m = &NAT_AT(object_models, o->model);
        if (m->trackB != -1)
            o->handle = camera_track_entry(o, m->voice_volume, m->trackB, m->voice_value);
        else
            o->handle = -1;
        o->state = 2;
    }
}

PPRet pp_thunk_anim_object_sound_start_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_object_sound_start_b(level_object_at(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_anim_object_sound_start_b = { "anim_object_sound_start_b", 0x800BF1C8u, "i", 'v', 32, pp_thunk_anim_object_sound_start_b, 'g' };
