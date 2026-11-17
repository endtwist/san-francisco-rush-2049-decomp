# tests/oracle_world/sources.mk — the world batch oracle's ports (tree-relative; ). It was the wildcard
# overrides/*.c plus gen/*.c without the files an override replaces (those gen/ copies were deleted).
WORLD_GEN_SRCS := \
  render/anim_state_update.c \
  frontend/results_screen_step.c \
  render/display_enable.c \
  objects/car_anim_slot_update.c \
  render/draw_tex_rect.c \
  save/pak_state_reset.c \
  camera/view_fog_set.c \
  frontend/text_byte_len.c \
  save/profile_car_part_set.c \
  save/profile_coins_commit.c \
  save/profile_stats_commit.c \
  audio/car_sounds_start.c \
  frontend/options_menu_anim.c \
  frontend/results_cell_box_draw.c \
  hud/hud_lap_counter_anim.c \
  hud/hud_laptime_box_anim.c \
  frontend/pause_menu_draw.c \
  audio/audio_task_submit.c \
  render/snd_cmd_music_fade_handle.c \
  render/profile_battle_stats_accumulate.c \
  objects/object_bytes23_sum.c \
  objects/view_frame_quads_create.c \
  race/race_distance_stats_commit.c \
  camera/init_camera_on_track.c

WORLD_OVR_SRCS := \
  physics/impact_state_reset.c \
  render/car_visuals_update.c \
  objects/anim_object_sound_update.c \
  render/race_prepare_step.c \
  save/pak_block_verify.c \
  hud/hud_speed_bg_anim.c \
  objects/hud_time_remaining_clock.c \
  cars/respawn_node_select.c \
  race/race_clock_preset.c \
  frontend/title_text_draw.c \
  frontend/results_menu_draw.c \
  frontend/postrace_screen_draw.c \
  hud/hud_finish_panel_anim.c \
  hud/hud_laptime_popup_anim.c \
  hud/AnimateWrongWay.c \
  hud/AnimateFlag.c \
  battle/battle_round_text_draw.c \
  frontend/audio_options_draw.c \
  objects/video_options_names_layout.c \
  hud/hud_coin_icons_draw.c \
  physics/race_hud_and_hint_update.c \
  frontend/options_title_box_place.c

