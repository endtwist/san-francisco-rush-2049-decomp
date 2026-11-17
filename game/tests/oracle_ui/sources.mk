# tests/oracle_ui/sources.mk — the ui batch oracle's ports (tree-relative; docs/133). It was the wildcard
# gen/*.c (the validated, production ports) and unvalidated/*.c (candidates; all of them were drafts of
# functions production runs from a hand port, deleted in phase 1 step 1).
UI_GEN_SRCS := \
  frontend/attract_demo_handler.c \
  frontend/attract_mode_handler.c \
  frontend/attract_or_transition.c \
  frontend/attract_video_handler.c \
  input/control_settings.c \
  input/controller_poll.c \
  objects/car_effects_update.c \
  frontend/credits_screen.c \
  physics/debug_collision.c \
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
  frontend/game_results_input.c \
  track/world_raycast.c \
  input/input_process_controller.c \
  save/ghost_load_inflate.c \
  race/race_car_reset_check.c \
  frontend/text_draw_string.c \
  input/car_impact_feedback.c \
  frontend/text_line_height.c \
  frontend/font_size_set.c \
  modes/playgame_state_change.c \
  save/records_screen.c \
  frontend/options_menu_setup.c \
  save/save_write_data.c \
  frontend/text_font_set.c \
  save/pak_poll.c

UI_UNV_SRCS :=

