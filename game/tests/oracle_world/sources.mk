# tests/oracle_world/sources.mk — the world batch oracle's ports (tree-relative; docs/133). It was the wildcard
# overrides/*.c plus gen/*.c without the files an override replaces (those gen/ copies were deleted).
WORLD_GEN_SRCS := \
  render/anim_state_update.c \
  frontend/results_screen_step.c \
  render/display_enable.c \
  objects/entity_anim_texture.c \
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
  render/gfx_setup_e700.c \
  render/graphics_chunk.c \
  objects/object_bytes23_sum.c \
  objects/particle_lifetime_set.c \
  race/place_cars_in_order.c \
  track/world_effect_update.c \
  camera/init_camera_on_track.c \

WORLD_OVR_SRCS := \
  physics/impact_state_reset.c \
  render/car_visuals_update.c \
  objects/obj_sound_update.c \
  render/display_list_flush.c \
  save/pak_block_verify.c \
  hud/hud_speed_bg_anim.c \
  objects/emitter_update.c \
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
  frontend/game_results_render.c \
  objects/particle_render.c \
  hud/hud_player_icons.c \
  physics/skid_mark_render.c \
  frontend/time_result_display.c \

