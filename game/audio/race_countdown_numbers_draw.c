/*
 * race_countdown_numbers_draw — draws the race-start countdown number for each player.
 *
 * With show set, for each player (nplayers): a quad of four corner points is built in front of the player's view. Its depth is the fractional
 * part of viGetTimeToDeadline() - 0.001 times 12, but at least 5; the corners (template arr_801140F8) are rotated by the view matrix with
 * vec3_mul_mat3_signed and offset by the view position. The first time, the texture "CNTDWN3" is looked up (language index from lang - 1) and a
 * polygon record is allocated into arr_80154368[player]. Afterwards, when the countdown value (unk_80152032) has dropped below the last drawn
 * value (unk_801543A4), the last player's pass loads the texture "CNTDWN%d" for the new number and plays sfx 75 (3), 76 (2) or 77 (otherwise);
 * every pass updates the polygon with poly_record_set. With show clear the polygons are freed and the countdown value is reset to -1.
 *
 * ROM: 0x800B61FC (952 bytes)
 * Native: the quad and the texture-name buffer are one local; the callees that still take N64 addresses (vec3_mul_mat3_signed, prim_alloc,
 * poly_record_set, sprintf, MBOX_FindTexture_Err) get them from nat_local_addr / nat_map_n64 until they are converted. The matrix of a view is the
 * 36 bytes at +48 of its 152-byte record (the model names only some of its words); the name strings are the bytes of unk_80120288.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

void pp_race_countdown_numbers_draw(s32 show);

#define VIEW_MATRIX_OFFSET 48u   /* the 3x3 matrix inside a 152-byte view record */

/* the polygon record a handle names (the handle is the N64 address of the record) */
static PolyRecord *poly_of(u32 handle)
{
    void *p = nat_map_host(handle);

    if (p == NULL || nat_is_token(p))
        pp_fault("polygon handle is no record", handle);
    return (PolyRecord *)p;
}

void pp_race_countdown_numbers_draw(s32 show)
{
    struct {
        f32 quad[4][3];   /* the four corners */
        char name[32];    /* the texture name */
    } frame;
    u32 fa;
    s32 player;
    s32 i;

    memset(&frame, 0, sizeof frame);
    fa = nat_local_addr(&frame, sizeof frame);
    for (player = 0; player < nplayers; player++) {
        u32 *poly = &NAT_AT(arr_80154368, player);

        if (show) {
            const View *view = &NAT_AT(views, player);
            f32 t = viGetTimeToDeadline() - 0.001f;
            f32 size = (t - (f32)pp_f2i_s32(t)) * 12.0f;

            if (size < 5.0f)
                size = 5.0f;
            for (i = 0; i < 4; i++) {
                arr_801140F8[i].unk_8 = size;
                vec3_mul_mat3_signed(nat_map_n64(&arr_801140F8[i]), fa + (u32)i * 12u, nat_map_n64(view) + VIEW_MATRIX_OFFSET);
                frame.quad[i][0] += view->pos_24[0];
                frame.quad[i][1] += view->pos_24[1];
                frame.quad[i][2] += view->pos_24[2];
            }
            if (*poly == 0) {
                MBOX_FindTexture_Err(nat_map_n64(&unk_80120288.unk_0[0]), nat_map_n64(&unk_80154398), 0, (s32)(s8)(lang.unk_0_0 - 1), 1);
                *poly = prim_alloc(4, fa, unk_80154398, nat_map_n64(&unk_801140F4), (u16)((1 << player) | 33472), 1);
                unk_801543A4 = 4;
            } else if (unk_80152032 < unk_801543A4) {
                if (player + 1 == nplayers) {
                    rom_sprintf(fa + (u32)offsetof(__typeof__(frame), name), nat_map_n64(&unk_80120288.unk_0[8]), (s32)unk_80152032);
                    MBOX_FindTexture_Err(fa + (u32)offsetof(__typeof__(frame), name), nat_map_n64(&unk_80154398), 0, (s32)(s8)(lang.unk_0_0 - 1), 1);
                    unk_801543A4 = (u16)unk_80152032;
                    if (unk_80152032 == 3)
                        rom_sfx_play(75, 0, 1, 0);
                    else if (unk_80152032 == 2)
                        rom_sfx_play(76, 0, 1, 0);
                    else
                        rom_sfx_play(77, 0, 1, 0);
                }
                poly_record_set(*poly, 4, fa, unk_80154398, nat_map_n64(&unk_801140F4), 0, 1);
                poly_of(*poly)->flags &= 32767;
            } else {
                poly_record_set(*poly, 4, fa, unk_80154398, nat_map_n64(&unk_801140F4), 0, 1);
            }
        } else if (*poly != 0) {
            poly_record_free(*poly);
            *poly = 0;
            unk_80152032 = -1;
        }
    }
    nat_local_release(&frame);
}

PPRet pp_thunk_race_countdown_numbers_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_countdown_numbers_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_countdown_numbers_draw = { "race_countdown_numbers_draw", 0x800B61FCu, "i", 'v', 32, pp_thunk_race_countdown_numbers_draw, 'g' };
