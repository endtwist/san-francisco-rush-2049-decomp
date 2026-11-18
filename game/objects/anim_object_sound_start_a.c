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
#include "state.h"
#include "rom_calls.h"

static s32 pp_camera_track_entry(u32 cam, f32 f2C, s32 id, s32 s28);
void pp_anim_object_sound_start_a(u32 cam);

static /* camera_track_entry @ 0x00000000 */
s32 pp_camera_track_entry(u32 cam, f32 f2C, s32 id, s32 s28)
{
    {
        if (LD(g_sfx_enable) == 0)
            {
                return -1;
            }
        if (id == -1)
            {
                return -1;
            }
        return voice_play_3d(cam + 56 /*Camera.pos*/, (s32)0x801141B0u, f2C, 0.0f, 1.0f, 0.0f, id, 0, s28, 128);
    }
}

/* camera_aspect_ratio @ 0x800BF394 */
void pp_anim_object_sound_start_a(u32 cam)
{
    {
        u32 t;
        voice_release(pp_ld_s32(cam + 96 /*Camera.handle*/));
        t = 0x80117530u + (u32)pp_ld_s16(cam + 16 /*Camera.tbl*/) * 48u;
        if (pp_ld_s32(t + 28 /*CamTbl.trackA*/) != -1)
            {
                pp_st_s32(cam + 96 /*Camera.handle*/, pp_camera_track_entry(cam, pp_ld_f32(t + 44 /*CamTbl.f2C*/), pp_ld_s32(t + 28 /*CamTbl.trackA*/), pp_ld_s32(t + 40 /*CamTbl.s28*/)));
            }
        else
            {
                pp_st_s32(cam + 96 /*Camera.handle*/, -1);
            }
        pp_st_s8(cam + 100 /*Camera.state*/, 0);
    }
}

PPRet pp_thunk_anim_object_sound_start_a(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_object_sound_start_a(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_anim_object_sound_start_a = { "anim_object_sound_start_a", 0x800BF394u, "i", 'v', 32, pp_thunk_anim_object_sound_start_a, 'g' };
