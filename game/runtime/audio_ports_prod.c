/*
 * audio_ports_prod -- registry entries (pp_thunk_* / pp_info_*) of the audio functions in the production build: the entry that
 * the per-function differential (diffcheck) and the registry dispatch use. The functions themselves are plain C in game/audio/.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_view.h"
#include "native/nat_nb.h"
#include "native/nat_road_table.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "audio/audio_thread.h"

/* audio/audio_init.c */
void pp_audio_init(u32 a0, u32 a1, u32 a2);

PPRet pp_thunk_audio_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_audio_init(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_audio_init = { "audio_init", 0x800A5D34u, "iii", 'v', 32, pp_thunk_audio_init, 'o' };

/* audio/audio_options_input.c */
void pp_audio_options_input(void);

PPRet pp_thunk_audio_options_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_input();
    return r;
}
const PPPortInfo pp_info_audio_options_input = { "audio_options_input", 0x800D7634u, "", 'v', 32, pp_thunk_audio_options_input, 'g' };

/* audio/audio_task_submit.c */
void pp_audio_task_submit(const AudioTask *task);

PPRet pp_thunk_audio_task_submit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 os_task = a[0].v.i;
    AudioTask task;
    task.commands = (const AudioBlock *)nat_map_host(nb_get_u32(os_task + 0x30u));
    task.blocks = nb_get_u32(os_task + 0x34u);
    pp_audio_task_submit(&task);
    return r;
}
const PPPortInfo pp_info_audio_task_submit = { "audio_task_submit", 0x8010FBE0u, "i", 'v', 32, pp_thunk_audio_task_submit, 'g' };

/* audio/car_engine_sound_update.c */
void pp_car_engine_sound_update(Car *vehicle);

PPRet pp_thunk_car_engine_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_engine_sound_update((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_engine_sound_update = { "car_engine_sound_update", 0x800E0050u, "i", 'v', 32, pp_thunk_car_engine_sound_update, 'g' };

/* audio/car_paint_palette_build.c */
void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third);

PPRet pp_thunk_car_paint_palette_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_paint_palette_build((s16)a[0].v.i, (s16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_car_paint_palette_build = { "car_paint_palette_build", 0x800B10D4u, "iiiii", 'v', 32, pp_thunk_car_paint_palette_build, 'g' };

/* audio/car_scene_slots_init.c */
void pp_car_scene_slots_init(s16 slot);

PPRet pp_thunk_car_scene_slots_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_scene_slots_init((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_scene_slots_init = { "car_scene_slots_init", 0x800B0C48u, "i", 'v', 32, pp_thunk_car_scene_slots_init, 'g' };

/* audio/car_sound_update.c */
void pp_car_sound_update(Car *model);

PPRet pp_thunk_car_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sound_update((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_sound_update = { "car_sound_update", 0x800E05F0u, "i", 'v', 32, pp_thunk_car_sound_update, 'g' };

/* audio/car_sounds_start.c */
void pp_car_sounds_start(Car *vehicle);

PPRet pp_thunk_car_sounds_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sounds_start((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_sounds_start = { "car_sounds_start", 0x800D5E64u, "i", 'v', 32, pp_thunk_car_sounds_start, 'g' };

/* audio/effect_node_texture_anim_step.c */
void pp_effect_node_texture_anim_step(EffectNode *obj, s16 mode);

PPRet pp_thunk_effect_node_texture_anim_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_node_texture_anim_step((EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_effect_node_texture_anim_step = { "effect_node_texture_anim_step", 0x80094888u, "ii", 'v', 32, pp_thunk_effect_node_texture_anim_step, 'g' };

/* audio/gate_cross_indices_update.c */
void pp_gate_cross_indices_update(s16 mode);

PPRet pp_thunk_gate_cross_indices_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gate_cross_indices_update((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_gate_cross_indices_update = { "gate_cross_indices_update", 0x800BA7C4u, "i", 'v', 32, pp_thunk_gate_cross_indices_update, 'g' };

/* audio/gate_node_cross_find.c */
s32 pp_gate_node_cross_find(s16 who, s16 route);

PPRet pp_thunk_gate_node_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_road_table();
    r.i = (u32)pp_gate_node_cross_find((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_gate_node_cross_find = { "gate_node_cross_find", 0x800BA46Cu, "ii", 'i', 32, pp_thunk_gate_node_cross_find, 'g' };

/* audio/music_start_selected.c */
void pp_music_start_selected(s32 mode);

PPRet pp_thunk_music_start_selected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_start_selected((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_music_start_selected = { "music_start_selected", 0x800D6160u, "i", 'v', 32, pp_thunk_music_start_selected, 'g' };

/* audio/sound_cmd_thread.c */
void pp_sound_cmd_thread(void *arg);

PPRet pp_thunk_sound_cmd_thread(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* thunk-side glue (it goes with the switch to native state): the sound a command slot names is a heap record the image import does not make */
    for (u32 i = 0; i < 128; i++) {
        SndCmdSlot *slot = &snd_cmd_pool[i];

        if (slot->node != NULL && nat_obj_n64(slot->node) == 0)
            slot->node = (SndNode *)nat_obj_at(NAT_SID_SndNode, nat_map_n64(slot->node));
    }
    pp_sound_cmd_thread(NULL);
    return r;
}
const PPPortInfo pp_info_sound_cmd_thread = { "sound_cmd_thread", 0x800992ACu, "i", 'v', 32, pp_thunk_sound_cmd_thread, 'o' };

/* audio/sound_emitters_spatialize.c */
void pp_sound_emitters_spatialize(void);

PPRet pp_thunk_sound_emitters_spatialize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_emitters_spatialize();
    return r;
}
const PPPortInfo pp_info_sound_emitters_spatialize = { "sound_emitters_spatialize", 0x80098AE4u, "", 'v', 32, pp_thunk_sound_emitters_spatialize, 'o' };

/* audio/sound_frame_update.c */
void pp_sound_frame_update(void);

PPRet pp_thunk_sound_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_frame_update();
    return r;
}
const PPPortInfo pp_info_sound_frame_update = { "sound_frame_update", 0x80098FB8u, "", 'v', 32, pp_thunk_sound_frame_update, 'o' };

/* audio/voice_manager_shutdown.c */
void voice_manager_shutdown(void);

PPRet pp_thunk_voice_manager_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    voice_manager_shutdown();
    return r;
}
const PPPortInfo pp_info_voice_manager_shutdown = { "voice_manager_shutdown", 0x800C8918u, "", 'v', 32, pp_thunk_voice_manager_shutdown, 'g' };

