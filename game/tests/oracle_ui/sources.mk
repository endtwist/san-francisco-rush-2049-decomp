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
  race/countdown.c \
  objects/cpak_read.c \
  frontend/credits_screen.c \
  physics/debug_collision.c \
  hud/explosion_effect.c \
  save/func_800A1BB4.c \
  save/func_800CCE5C.c \
  ai/func_800D9058.c \
  frontend/func_800DD0C0.c \
  physics/func_800DED78.c \
  input/func_800E7038.c \
  input/func_800E7134.c \
  frontend/func_80101D84.c \
  frontend/func_8010A8D0.c \
  frontend/func_8010AEAC.c \
  frontend/game_results_input.c \
  track/input_deadzone_apply.c \
  input/input_process_controller.c \
  save/menu_back.c \
  race/menu_controller_remap.c \
  frontend/menu_input_process.c \
  input/mode_select_handler.c \
  frontend/object_bytes_sum_global.c \
  frontend/object_create.c \
  modes/playgame_state_change.c \
  save/records_screen.c \
  frontend/replay_save_prompt.c \
  save/save_write_data.c \
  frontend/slot_state_setup.c \
  race/stunt_combo_display.c \
  save/track_render_process.c \

UI_UNV_SRCS := \

