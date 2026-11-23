/*
 * race_countdown_numbers_draw — draws the race-start countdown number for each player.
 *
 * With show set, for each player (nplayers): a quad of four corner points is built in front of the player's view. Its depth is the fractional
 * part of the time to the frame deadline - 0.001 times 12, but at least 5; the corners (+-1, +-1 and that depth) are rotated by the view matrix
 * with vec3_mul_mat3_signed and offset by the view position. The first time, the texture "CNTDWN3" is looked up (language index from lang - 1)
 * and a polygon record is allocated into the player's countdown polygon word. Afterwards, when the countdown value has dropped below the last
 * drawn value, the last player's pass loads the texture "CNTDWN%d" for the new number and plays sfx 75 (3), 76 (2) or 77 (otherwise); every
 * pass updates the polygon with poly_record_set. With show clear the polygons are freed and the countdown value is reset to -1.
 *
 * ROM: 0x800B61FC (952 bytes)
 * Native: the quad and the texture-name buffer are one local frame; every callee takes typed pointers (vec3_mul_mat3_signed, prim_alloc,
 * poly_record_set, nat_sprintf, pp_MBOX_FindTexture_Err). A polygon is a record of poly_records named by its index; a player's countdown polygon
 * is a pointer to its record (countdown_polys, none: NULL). The matrix of a view is its rot_30 member; the name strings are
 * the bytes of countdown_texture_names.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_host.h"
#include "native/ptr_placeholders.h"
#include "render/poly_native.h"
f32 pp_shim_viGetTimeToDeadline(void);   /* runtime/shims/shims.c: (deadline - tick) * seconds per tick */
void vec3_mul_mat3_signed(const f32 *vec, f32 *out, const f32 *mat);   /* math/vec3_mul_mat3_signed.c */
s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/prim_alloc.c */
void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/poly_record_set.c */
void poly_record_free(s32 record);   /* render/poly_record_free.c */
s32 pp_sfx_play(s32 arg0, s32 arg1, s32 arg2, u8 arg3);
void * pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);

void pp_race_countdown_numbers_draw(s32 show);

/* the number of a polygon record of the pool (the polygons are named by it) */
static s32 poly_record_index(const PolyRecord *record)
{
    return (s32)(record - poly_records);
}

/* the x and y of the four corners of the quad (the template table holds them with the depth as the third word) */
static const f32 corner_xy[4][2] = { { 1.0f, 1.0f }, { -1.0f, 1.0f }, { -1.0f, -1.0f }, { 1.0f, -1.0f } };

void pp_race_countdown_numbers_draw(s32 show)
{
    struct {
        f32 quad[4][3];   /* the four corners */
        char name[32];    /* the texture name */
    } frame;
    s32 player;
    s32 i;

    memset(&frame, 0, sizeof frame);
    for (player = 0; player < nplayers; player++) {
        PolyRecord **poly = &NAT_AT(countdown_polys, player);

        if (show) {
            const View *view = &NAT_AT(views, player);
            f32 t = pp_shim_viGetTimeToDeadline() - 0.001f;
            f32 size = (t - (f32)pp_f2i_s32(t)) * 12.0f;

            if (size < 5.0f)
                size = 5.0f;
            for (i = 0; i < 4; i++) {
                f32 corner[3];

                countdown_corners[i].z = size;
                corner[0] = corner_xy[i][0];
                corner[1] = corner_xy[i][1];
                corner[2] = size;
                vec3_mul_mat3_signed(corner, frame.quad[i], view->mirror_rot);
                frame.quad[i][0] += view->eye[0];
                frame.quad[i][1] += view->eye[1];
                frame.quad[i][2] += view->eye[2];
            }
            if (*poly == NULL) {
                s32 record;

                pp_MBOX_FindTexture_Err((const char *)&countdown_texture_names.names[0], (s16 *)&countdown_texture, 0, (s8)(lang.language - 1), 1);
                record = prim_alloc(4, (const Vec3 *)frame.quad, countdown_texture, &attract_run_state.countdown_color, (u16)((1 << player) | 33472), 1);
                *poly = record < 0 ? NULL : &POLY_RECORD(record);
                countdown_shown_number = 4;
            } else if (countdown_value < countdown_shown_number) {
                if (player + 1 == nplayers) {
                    nat_sprintf(frame.name, (const char *)&countdown_texture_names.names[8], (s32)countdown_value);
                    pp_MBOX_FindTexture_Err(frame.name, (s16 *)&countdown_texture, 0, (s8)(lang.language - 1), 1);
                    countdown_shown_number = (u16)countdown_value;
                    if (countdown_value == 3)
                        pp_sfx_play(75, 0, 1, 0);
                    else if (countdown_value == 2)
                        pp_sfx_play(76, 0, 1, 0);
                    else
                        pp_sfx_play(77, 0, 1, 0);
                }
                poly_record_set(poly_record_index(*poly), 4, (const Vec3 *)frame.quad, countdown_texture, &attract_run_state.countdown_color, 0, 1);
                (*poly)->flags &= 32767;
            } else {
                poly_record_set(poly_record_index(*poly), 4, (const Vec3 *)frame.quad, countdown_texture, &attract_run_state.countdown_color, 0, 1);
            }
        } else if (*poly != NULL) {
            poly_record_free(poly_record_index(*poly));
            *poly = NULL;
            countdown_value = -1;
        }
    }
}
