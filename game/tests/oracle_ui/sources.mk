# tests/oracle_ui/sources.mk — the ui batch oracle's ports (tree-relative; ). It was the wildcard
# gen/*.c (the validated, production ports) and unvalidated/*.c (candidates; all of them were drafts of
# functions production runs from a hand port, deleted in phase 1 step 1).
UI_GEN_SRCS := \
  frontend/prompt_box_title_three_options_draw.c \
  frontend/prompt_box_title_draw.c \
  frontend/gfx_frame_begin.c \
  frontend/prompt_box_title_two_options_draw.c \
  input/prompt_box_update.c \
  input/controller_poll.c \
  objects/car_effects_update.c \
  frontend/audio_options_exit.c \
  physics/attract_state_run.c \
  hud/AnimateSpeed.c \
  save/pak_port_dirty_refresh.c \
  save/profile_ctrl_config_set.c \
  ai/mainui_ncols_update.c \
  frontend/prompt_box_text_draw.c \
  physics/impact_point_record.c \
  input/input_init.c \
  input/pad_process.c \
  frontend/results_standings_stunt_draw.c \
  frontend/options_hud_list_draw.c \
  frontend/options_screen_draw.c \
  frontend/results_menu_row_blit_update.c \
  track/world_raycast.c \
  input/trk_poly_segment_test.c \
  save/ghost_load_inflate.c \
  race/race_car_reset_check.c \
  frontend/text_draw_string.c \
  input/car_impact_feedback.c \
  frontend/text_line_height.c \
  frontend/font_size_set.c \
  modes/playgame_state_change.c \
  save/race_hud_release.c \
  frontend/options_menu_setup.c \
  save/blast_effect_spawn.c \
  frontend/text_font_set.c \
  save/pak_poll.c

UI_UNV_SRCS :=

