# tests/oracle_world/sources.mk — the world batch oracle's ports (tree-relative; docs/133). It was the wildcard
# overrides/*.c plus gen/*.c without the files an override replaces (those gen/ copies were deleted).
WORLD_GEN_SRCS := \
  render/anim_state_update.c \
  frontend/billboard_render.c \
  render/display_enable.c \
  objects/entity_anim_texture.c \
  render/func_80087110.c \
  save/func_800A3724.c \
  camera/func_800A7480.c \
  frontend/func_800B66B0.c \
  save/func_800C7578.c \
  save/func_800CD798.c \
  save/func_800CD8EC.c \
  audio/func_800D5E64.c \
  frontend/func_800DA2C0.c \
  frontend/func_80100D5C.c \
  hud/func_80107EDC.c \
  hud/func_80108154.c \
  frontend/func_8010B7FC.c \
  audio/func_8010FBE0.c \
  render/gfx_setup_e700.c \
  render/graphics_chunk.c \
  objects/object_bytes23_sum.c \
  objects/particle_lifetime_set.c \
  race/place_cars_in_order.c \
  track/world_effect_update.c \
  camera/world_object_destroy.c \

WORLD_OVR_SRCS := \
  physics/best_times_display.c \
  render/buffer_swap.c \
  objects/camera_look_at_point.c \
  render/display_list_flush.c \
  save/draw_ui_element.c \
  hud/dust_cloud_effect.c \
  objects/emitter_update.c \
  cars/func_800D348C.c \
  race/func_800E762C.c \
  frontend/func_80100B8C.c \
  frontend/func_8010221C.c \
  frontend/func_80105480.c \
  hud/func_80105EA8.c \
  hud/func_801084D4.c \
  hud/func_80108AB0.c \
  hud/func_80109F54.c \
  battle/func_8010B5D0.c \
  frontend/game_results_render.c \
  objects/particle_render.c \
  hud/particles_update.c \
  physics/skid_mark_render.c \
  frontend/time_result_display.c \

