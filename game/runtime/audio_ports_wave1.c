/*
 * audio_ports_wave1 -- registry entries (pp_thunk_* / pp_info_*) of the audio functions in the wave-1 oracle and production build: the entry that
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

/* audio/audio_shutdown.c */
void pp_audio_shutdown(void);

PPRet pp_thunk_audio_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_shutdown();
    return r;
}
const PPPortInfo pp_info_audio_shutdown = { "audio_shutdown", 0x800A4C54u, "", 'v', 32, pp_thunk_audio_shutdown, 'g' };

/* audio/audio_thread_main.c */
void pp_audio_thread_main(void *arg);

PPRet pp_thunk_audio_thread_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_thread_main(NULL);
    return r;
}
const PPPortInfo pp_info_audio_thread_main = { "audio_thread_main", 0x8008AA40u, "i", 'v', 32, pp_thunk_audio_thread_main, 'o' };

/* audio/blit_controllers_present_update.c */
s32 pp_blit_controllers_present_update(Blit *spr);

PPRet pp_thunk_blit_controllers_present_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_blit_controllers_present_update((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_blit_controllers_present_update = { "blit_controllers_present_update", 0x80094FE8u, "i", 'i', 32, pp_thunk_blit_controllers_present_update, 'g' };

/* audio/car_model_appearance_set.c */
void pp_car_model_appearance_set(s16 player, u8 mode, s32 apply);

PPRet pp_thunk_car_model_appearance_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_appearance_set((s16)a[0].v.i, (u8)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_appearance_set = { "car_model_appearance_set", 0x800B200Cu, "iii", 'v', 32, pp_thunk_car_model_appearance_set, 'g' };

/* audio/car_model_ids_lookup.c */
void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model);

PPRet pp_thunk_car_model_ids_lookup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_ids_lookup((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_ids_lookup = { "car_model_ids_lookup", 0x800B2828u, "iii", 'v', 32, pp_thunk_car_model_ids_lookup, 'g' };

/* audio/car_model_tables_init.c */
void pp_car_model_tables_init(s32 for_game);

PPRet pp_thunk_car_model_tables_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_tables_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_tables_init = { "car_model_tables_init", 0x800B2928u, "i", 'v', 32, pp_thunk_car_model_tables_init, 'g' };

/* audio/car_sfx_play_at.c */
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

PPRet pp_thunk_car_sfx_play_at(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 position[3];
    nat_f32_in(position, a[2].v.i, 3);
    r.i = (u32)pp_car_sfx_play_at((s32)a[0].v.i, (s32)a[1].v.i, position, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_car_sfx_play_at = { "car_sfx_play_at", 0x800FEA00u, "iiii", 'i', 32, pp_thunk_car_sfx_play_at, 'g' };

/* audio/car_sound_reset.c */
void pp_car_sound_reset(s16 arg0);

PPRet pp_thunk_car_sound_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sound_reset((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_sound_reset = { "car_sound_reset", 0x800D5828u, "i", 'v', 32, pp_thunk_car_sound_reset, 'g' };

/* audio/car_sounds_stop.c */
void pp_car_sounds_stop(Car *car);

PPRet pp_thunk_car_sounds_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sounds_stop((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_sounds_stop = { "car_sounds_stop", 0x800D5524u, "i", 'v', 32, pp_thunk_car_sounds_stop, 'g' };

/* audio/controller_input_state_clear.c */
void pp_controller_input_state_clear(void);

PPRet pp_thunk_controller_input_state_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_input_state_clear();
    return r;
}
const PPPortInfo pp_info_controller_input_state_clear = { "controller_input_state_clear", 0x800B6024u, "", 'v', 32, pp_thunk_controller_input_state_clear, 'g' };

/* audio/heap_block_use_count_adjust.c */
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);

PPRet pp_thunk_heap_block_use_count_adjust(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_block_use_count_adjust(nat_map_host(a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_use_count_adjust = { "heap_block_use_count_adjust", 0x800962D4u, "ii", 'v', 32, pp_thunk_heap_block_use_count_adjust, 'g' };

/* audio/heap_free_bytes.c */
u32 pp_heap_free_bytes(u32 heap);

PPRet pp_thunk_heap_free_bytes(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_free_bytes(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_free_bytes = { "heap_free_bytes", 0x800BAF98u, "i", 'i', 32, pp_thunk_heap_free_bytes, 'g' };

/* audio/menu_input_sound_leftright.c */
void pp_menu_input_sound_leftright(s32 arg0);

PPRet pp_thunk_menu_input_sound_leftright(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_input_sound_leftright((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_input_sound_leftright = { "menu_input_sound_leftright", 0x800B5F88u, "i", 'v', 32, pp_thunk_menu_input_sound_leftright, 'g' };

/* audio/menu_input_sound_updown.c */
void pp_menu_input_sound_updown(s32 arg0);

PPRet pp_thunk_menu_input_sound_updown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_input_sound_updown((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_input_sound_updown = { "menu_input_sound_updown", 0x800B5F4Cu, "i", 'v', 32, pp_thunk_menu_input_sound_updown, 'g' };

/* audio/movcoll_restore_tag.c */
void pp_movcoll_restore_tag(s32 arg0);

PPRet pp_thunk_movcoll_restore_tag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_movcoll_restore_tag((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_restore_tag = { "movcoll_restore_tag", 0x800B2D20u, "i", 'v', 32, pp_thunk_movcoll_restore_tag, 'g' };

/* audio/music_stop.c */
void pp_music_stop(void);

PPRet pp_thunk_music_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_stop();
    return r;
}
const PPPortInfo pp_info_music_stop = { "music_stop", 0x80096238u, "", 'v', 32, pp_thunk_music_stop, 'g' };

/* audio/snd_cmd_music_fade_post.c */
void pp_snd_cmd_music_fade_post(s32 arg0);

PPRet pp_thunk_snd_cmd_music_fade_post(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_music_fade_post((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_post = { "snd_cmd_music_fade_post", 0x800D6E00u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_post, 'g' };

/* audio/snd_free.c */
void pp_snd_free(s32 h);

PPRet pp_thunk_snd_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_free((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_free = { "snd_free", 0x80091C04u, "i", 'v', 32, pp_thunk_snd_free, 'g' };

/* audio/snd_listeners_free.c */
void pp_snd_listeners_free(void);

PPRet pp_thunk_snd_listeners_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_free();
    return r;
}
const PPPortInfo pp_info_snd_listeners_free = { "snd_listeners_free", 0x800D5374u, "", 'v', 32, pp_thunk_snd_listeners_free, 'g' };

/* audio/snd_play.c */
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

PPRet pp_thunk_snd_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_play(a[0].v.i, a[1].v.i, a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_snd_play = { "snd_play", 0x80092360u, "iiii", 'i', 32, pp_thunk_snd_play, 'g' };

/* audio/snd_start_cmd.c */
u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z);

PPRet pp_thunk_snd_start_cmd(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_start_cmd(a[0].v.i, a[1].v.i, a[2].v.i, (u8)a[3].v.i, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_snd_start_cmd = { "snd_start_cmd", 0x800D5C90u, "iiiifff", 'i', 32, pp_thunk_snd_start_cmd, 'g' };

/* audio/snd_volume_set.c */
void pp_snd_volume_set(s32 h, f32 opacity);

PPRet pp_thunk_snd_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_volume_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_snd_volume_set = { "snd_volume_set", 0x80091E5Cu, "if", 'v', 32, pp_thunk_snd_volume_set, 'g' };

/* audio/voice_is_playing.c */
s32 pp_voice_is_playing(s32 h);

PPRet pp_thunk_voice_is_playing(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_is_playing((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_is_playing = { "voice_is_playing", 0x800BF148u, "i", 'i', 32, pp_thunk_voice_is_playing, 'g' };

/* audio/voice_play_3d.c */
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);

PPRet pp_thunk_voice_play_3d(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        f32 pos[3];

        pos[0] = nt_rdf(a[0].v.i);
        pos[1] = nt_rdf(a[0].v.i + 4);
        pos[2] = nt_rdf(a[0].v.i + 8);
        r.i = (u32)pp_voice_play_3d(pos, a[1].v.i, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.i, a[7].v.i, a[8].v.i, (u8)a[9].v.i);
    }
    return r;
}
const PPPortInfo pp_info_voice_play_3d = { "voice_play_3d", 0x800AED64u, "iiffffiiii", 'i', 32, pp_thunk_voice_play_3d, 'g' };

/* audio/voice_playing_check.c */
s32 pp_voice_playing_check(s32 arg0);

PPRet pp_thunk_voice_playing_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_playing_check((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_playing_check = { "voice_playing_check", 0x800BF0A4u, "i", 'i', 32, pp_thunk_voice_playing_check, 'g' };

/* audio/voice_position_set.c */
void pp_voice_position_set(s32 h, const f32 *p, s32 unused, f32 a, f32 b);

PPRet pp_thunk_voice_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 p[3];
    s32 i;
    for (i = 0; i < 3; i++)
        p[i] = nt_rdf(a[1].v.i + (u32)i * 4u);
    pp_voice_position_set((s32)a[0].v.i, p, (s32)a[2].v.i, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_voice_position_set = { "voice_position_set", 0x800BF2B8u, "iiiff", 'v', 32, pp_thunk_voice_position_set, 'g' };

/* audio/voice_release.c */
void pp_voice_release(s32 h);

PPRet pp_thunk_voice_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_release((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_release = { "voice_release", 0x800BF024u, "i", 'v', 32, pp_thunk_voice_release, 'g' };

/* audio/voices_shutdown.c */
void pp_voices_shutdown(void);

PPRet pp_thunk_voices_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_shutdown();
    return r;
}
const PPPortInfo pp_info_voices_shutdown = { "voices_shutdown", 0x800A4B6Cu, "", 'v', 32, pp_thunk_voices_shutdown, 'g' };

