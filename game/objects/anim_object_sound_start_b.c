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

static s32 pp_camera_track_entry(u32 cam, f32 f2C, s32 id, s32 s28);
void pp_anim_object_sound_start_b(u32 cam);

static /* camera_track_entry @ 0x00000000 */
s32 pp_camera_track_entry(u32 cam, f32 f2C, s32 id, s32 s28)
{
    {
        if (pp_ld_s8(0x8010FFC0u) == 0)
            {
                return -1;
            }
        if (id == -1)
            {
                return -1;
            }
        return (s32)pp_call_i(0x800AED64u, "iiffffiiii", "voice_play_3d", 10, pp_ai(cam + 56 /*Camera.pos*/), pp_ai((u32)(s32)0x801141B0u), pp_af(f2C), pp_af(0.0f), pp_af(1.0f), pp_af(0.0f), pp_ai((u32)id), pp_ai(0), pp_ai((u32)s28), pp_ai(128));
    }
}

/* camera_fov_control @ 0x800BF1C8 */
void pp_anim_object_sound_start_b(u32 cam)
{
    {
        u32 t;
        if (pp_ld_s8(cam + 100 /*Camera.state*/) != 2 && (pp_ld_s8(cam + 100 /*Camera.state*/) != 0 || (s32)pp_call_i(0x800BF148u, "i", "voice_is_playing", 1, pp_ai((u32)pp_ld_s32(cam + 96 /*Camera.handle*/))) == 0))
            {
                pp_call_v(0x800BF024u, "i", "voice_release", 1, pp_ai((u32)pp_ld_s32(cam + 96 /*Camera.handle*/)));
                t = 0x80117530u + (u32)pp_ld_s16(cam + 16 /*Camera.tbl*/) * 48u;
                if (pp_ld_s32(t + 36 /*CamTbl.trackB*/) != -1)
                    {
                        pp_st_s32(cam + 96 /*Camera.handle*/, pp_camera_track_entry(cam, pp_ld_f32(t + 44 /*CamTbl.f2C*/), pp_ld_s32(t + 36 /*CamTbl.trackB*/), pp_ld_s32(t + 40 /*CamTbl.s28*/)));
                    }
                else
                    {
                        pp_st_s32(cam + 96 /*Camera.handle*/, -1);
                    }
                pp_st_s8(cam + 100 /*Camera.state*/, 2);
            }
    }
}

PPRet pp_thunk_anim_object_sound_start_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_object_sound_start_b(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_anim_object_sound_start_b = { "anim_object_sound_start_b", 0x800BF1C8u, "i", 'v', 32, pp_thunk_anim_object_sound_start_b, 'g' };
