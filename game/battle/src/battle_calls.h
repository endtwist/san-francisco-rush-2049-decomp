/*
 * battle_calls — the functions of the main image that the battle overlay calls, with their native interfaces.
 *
 * Each is a C function of game/ (the file is named in its comment). The few that still take an address word for an object (a scene node's transform, a
 * texture record) are wrapped here, so that the battle code passes typed pointers and the conversion is in one place: battle_scene_create and
 * battle_node_texture_set. The wrappers go when those callees take typed pointers.
 *
 * ROM: none (C helper)
 */
#ifndef BATTLE_CALLS_H
#define BATTLE_CALLS_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/ptr_placeholders.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_thunk.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"

void (mat3_copy)(const f32 *src, f32 *dst);                                          /* math/mat3_copy.c */
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);                        /* math/mat3_mul_vec3.c: out = the rows of mat applied to vec */
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);                        /* math/vec3_mul_mat3.c */
void mat3_rotate_x(f32 angle, f32 (*uv)[3]);                                         /* math/mat3_rotate_x.c */
void mat3_rotate_y(f32 angle, f32 (*uv)[3]);                                         /* math/mat3_rotate_y.c */
void mat3_rotate_z(f32 angle, f32 (*uv)[3]);                                         /* math/mat3_rotate_z.c */
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);                      /* math/mat3_scale.c */
f32 pp_atan2f(f32 y, f32 x);                                                         /* math/atan2f.c */
f32 pp_rand_float_max(f32 max);                                                      /* math/rand_float_max.c */
u32 world_raycast_at(const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType);   /* track/world_raycast.c */
const CollPoly *trk_surface_probe_poly(f32 pos[3], f32 out[3], f32 mat[9]);                        /* camera/trk_surface_probe.c */
void pp_blast_effect_spawn(const void *src, s32 attach, f32 level, s32 cue);         /* save/blast_effect_spawn.c */
s32 voice_play_3d_checked(const f32 *pos, s32 second, f32 x, f32 y, f32 z, f32 scalar, s32 index, s32 mode, s32 flags, u8 final);   /* camera/voice_play_3d_checked.c */
s32 pp_venue_object_spawn_node(AnimScene *scene, ModelNode *model, s16 parent, const f32 *pos, s8 index, s32 place, s32 other);   /* physics/venue_object_spawn_node.c */
s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/prim_alloc.c */
void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/poly_record_set.c */
void poly_record_free(s32 record);                                                   /* render/poly_record_free.c */
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);                  /* render/scene_node_create.c */
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);               /* render/scene_node_free.c */
void scene_node_release_one(s16 index);                                              /* render/scene_node_release_one.c */
void scene_node_color_set(s16 index, const u32 *color);                              /* render/scene_node_color_set.c */
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);                  /* render/scene_node_tex_set.c */
void scene_node_hide(s32 node, s32 mode, u32 views);                                 /* render/scene_node_hide.c */
void scene_node_show(s32 node, s32 mode, u32 views);                                 /* render/scene_node_show.c */
void scene_node_id_set(s16 index, u16 value);                                        /* render/scene_node_id_set.c */
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);      /* frontend/res_record_find_by_name.c */
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);    /* hud/MBOX_FindTexture_Err.c */
s32 pp_sfx_play(s32 arg0, s32 arg1, s32 arg2, u8 arg3);                              /* audio/sfx_play.c */
u32 pp_heap_alloc(Heap *heap, u32 size);                                             /* memory/heap_alloc.c */
void effect_node_free(EffectNode *node, s32 unlink);
void RemoveBlit(Blit *blit);                                                         /* hud/RemoveBlit.c */                                 /* objects/effect_node_free.c */

/* the text and HUD routines the battle HUD calls */
void pp_text_depth_set(f32 value);                                                   /* frontend/text_depth_set.c: 0.0 starts a text frame, -1.0 ends it */
s32 pp_font_size_set(s32 sel);                                                       /* frontend/font_size_set.c */
void pp_text_mode_set(u32 first, u32 second);                                        /* frontend/text_mode_set.c */
void pp_text_color_set(s32 mode);                                                    /* frontend/text_color_set.c */
void pp_text_draw(s16 x, s16 y, const u8 *object);                                   /* frontend/text_draw.c */
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);   /* camera/text_draw_wrapped.c */
s32 pp_text_width(const u8 *str, s16 maxlen);                                        /* frontend/text_width.c */
s16 pp_text_line_height(void);                                                       /* frontend/text_line_height.c */
s16 pp_text_center_x(const u8 *str, s16 x);                                          /* audio/text_center_x.c: the x a string starts at to be centred on x */
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);                     /* render/rdl_text_sprintf.c */
arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);   /* frontend/ui_box_create.c */
void pp_ui_box_text_pair_set(arr_80116DE4_t *box, const u8 *first, const u8 *second);   /* modes/ui_box_text_pair_set.c */
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
void pp_UpdateBlit(Blit *spr);                                                       /* hud/UpdateBlit.c */
s8 pp_blit_hide_set(Blit *blit, s32 value);                                          /* input/blit_hide_set.c */
void screen_fade_set(f32 amount);                                                    /* render/screen_fade_set.c */
void view_screen_point_unproject(s32 view, const s16 *screen, const View *cam, f32 depth, f32 *out);   /* render/view_screen_point_unproject.c */
Xform *scene_node_matrix_get(s16 index);                                             /* render/scene_node_matrix_get.c */
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);                  /* render/scene_node_pose_set.c */

#ifndef RDL_I
#define RDL_I(v) { 'i', { .i = (s32)(v) } }
#define RDL_S(str) { 'p', { .p = (str) } }
#define RDL_END { 0, { .i = 0 } }
#endif

/* a scene node for resource `res` with the transform `xf` (NULL: none), under `parent` (the ROM's 0x8008E398: scene_node_create with the parent sign-extended from 16 bits) */
static inline s32 battle_scene_create(u32 res, Xform *xf, s32 parent, s32 flags)
{
    return scene_node_create((s32)res, xf, (s16)parent, flags);
}

/* the texture record `id` names: the frame table's bank id >> 10, entry id & 0x3FF */
static inline const NlTexture *battle_texture(u32 id)
{
    return &arr_80151AE8[id >> 10].first[id & 0x3FFu];
}

/* the node takes the texture record as its frame (the ROM's 0x8008D870 with the word -1) */
static inline void battle_node_texture_set(s32 node, const NlTexture *tex)
{
    pp_scene_node_tex_set((s16)node, (NlTexture *)tex, -1);
}

/* the name text of a player's profile: the name of the slot (ProfileSlot) the player's profile handle holds; a player without a profile has no name to draw */
static inline const u8 *battle_player_name(s32 player)
{
    const default_car_t *handle = NAT_AT(players, player).handle_48;

    if (handle == NULL || handle->object == NULL)
        pp_fault("battle_player_name: player without a profile", (u32)player);
    return handle->object->name;
}

static inline u32 battle_color_word(u8 r, u8 g, u8 b, u8 a)
{
    return (u32)r << 24 | (u32)g << 16 | (u32)b << 8 | a;
}
#endif
