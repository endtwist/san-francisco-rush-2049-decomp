/*
 * options_menu_anim — animates the options screen's 3D rows.
 *
 * Per frame it moves, scales and turns the scene nodes of the options rows (mat3_tilt_x, mat3_turn_z, mat3_scale; slide angles at 0x8011650C), shows or hides them (scene_node_show, scene_node_hide), and switches the
 * texture of the BUTTON and BUTTON_SELECT nodes for the selected row (0x80116D9C).
 *
 * ROM: 0x800DA2C0 (2316 bytes)
 *
 * dc-vary: 80152740=43000000; 80152740=42200000; 80152740=44200000; 80152740=3f800000
 *
 * Native: the rows are arr_8011650C (the model's 64-byte row records: kind, node, angle, matrix, position, alpha), the row enables options_menu_rows. The callees still take
 * N64 addresses: matrices and positions are passed as nat_map_n64 of their member, and the position copy and the error word of MBOX_FindTexture_Err are the cells of the
 * frame slots the unconverted port used (nat_frame.h; the position copy is read back from its cell). The colour word of the rows is the local `color` (alpha in its low byte),
 * copied into the scene nodes' colour word.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
#undef mat3_scale
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
#undef mat3_tilt_x
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
#undef mat3_turn_z
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */
void pp_options_menu_anim(void);

/* NOTE: string "BUTTON": 4 copies in the image; the retail code of options_menu_anim addresses 0x80121058 */

/* NOTE: string "BUTTON_SELECT": 4 copies in the image; the retail code of options_menu_anim addresses 0x80121048 */

#define FRAME 48                                        /* the unconverted port's frame size */
#define SLOT_POS 16                                     /* the copy of a row's position */
#define SLOT_ERR 40                                     /* the error word of MBOX_FindTexture_Err */

/* the old position of the row, as the position copy left it in its frame slot (word 1 is the vertical position) */
static f32 old_pos_y(void)
{
    u32 w = *NAT_FRAME_SLOT(FRAME, SLOT_POS + 4);
    f32 f;

    memcpy(&f, &w, sizeof f);
    return f;
}

static void pos_copy_to_frame(const arr_8011650C_t *row)
{
    rom_memcpy(nat_map_n64(NAT_FRAME_SLOT(FRAME, SLOT_POS)), nat_map_n64(row->pos), 12);
}

void pp_options_menu_anim(void)
{
    s8 flag;
    s32 i;
    s32 j;
    s32 n;
    s32 name;
    s32 yi;
    f32 y;
    f32 sel_y;
    f32 speed;
    u32 color;
    arr_8011650C_t *sel = &arr_8011650C[28];

    flag = 1;
    color = unk_80116DB0;
    if (options_menu.list_mode == 0)
        return;
    n = 0;
    for (j = 0; j < cursor_116D9C; j++) {
        if (NAT_AT(options_menu_rows, j).enabled != 0)
            n++;
    }
    pos_copy_to_frame(sel);
    sel->ang = sel->ang + 6.2831855f * tick_dt;
    if (6.2831855f < sel->ang)
        sel->ang = sel->ang - 6.2831855f;
    memcpy(sel->mat, identity, sizeof identity);
    sel->pos[0] = -1.6e2f;
    sel->pos[2] = 225.0f;
    sel_y = 75.0f - ((f32)n * 165.0f) / (f32)(options_menu_80149B84.row_count - 1);
    sel->pos[1] = sel_y;
    if (options_menu.snap == 0) {
        y = sel->pos[1];
        speed = options_menu_8015273C.row_speed;
        if (speed < (fabsf(y - old_pos_y()) * 6.0e1f) / 1.0e1f) {
            speed = (fabsf(y - old_pos_y()) * 6.0e1f) / 1.0e1f;
            if (!(speed < 5.4e2f))
                speed = 5.4e2f;
            if (!(1.8e2f < speed))
                speed = 1.8e2f;
        }
        if (old_pos_y() + speed * tick_dt < y) {
            sel->pos[1] = old_pos_y() + speed * tick_dt;
            options_menu_8015273C.row_speed = speed;
        } else if (y < old_pos_y() - speed * tick_dt) {
            sel->pos[1] = old_pos_y() - speed * tick_dt;
            options_menu_8015273C.row_speed = speed;
        } else {
            options_menu_8015273C.row_speed = 1.8e2f;
        }
    }
    mat3_turn_z(sel->ang, (f32 (*)[3])(sel->mat));
    mat3_tilt_x(1.5707964f, (f32 (*)[3])(sel->mat));
    mat3_scale((const f32 (*)[3])(sel->mat), (f32 (*)[3])(sel->mat), 0.4f);
    yi = pp_f2i_s32(sel_y * 1.33f + (f32)(n * 40));
    for (i = 0; i < 14; i++) {
        arr_8011650C_t *row = &arr_8011650C[i];
        arr_8011650C_t *row2 = &arr_8011650C[i + 14];

        if (i == cursor_116D9C) {
            if (row->ang < 3.1415927f)
                row->ang = row->ang + 12.566371f * tick_dt;
            if (3.1415927f < row->ang)
                row->ang = 3.1415927f;
            if (options_menu.snap != 0)
                row->ang = 3.1415927f;
        } else {
            if (0.0f < row->ang)
                row->ang = row->ang - 12.566371f * tick_dt;
            if (row->ang < 0.0f)
                row->ang = 0.0f;
            if (options_menu.snap != 0)
                row->ang = 0.0f;
        }
        row2->ang = row->ang;
        memcpy(row->mat, identity, sizeof identity);
        memcpy(row2->mat, identity, sizeof identity);
        pos_copy_to_frame(row);
        row->pos[0] = -9.0e1f;
        row->pos[1] = (f32)yi;
        row->pos[2] = 3.0e2f;
        if (options_menu.snap == 0) {
            speed = unk_80152740;
            if (speed < (fabsf(row->pos[1] - old_pos_y()) * 6.0e1f) / 1.0e1f) {
                speed = (fabsf(row->pos[1] - old_pos_y()) * 6.0e1f) / 1.0e1f;
                if (!(speed < 5.4e2f))
                    speed = 5.4e2f;
            }
            if (old_pos_y() + speed * tick_dt < row->pos[1]) {
                flag = 0;
                row->pos[1] = old_pos_y() + speed * tick_dt;
            } else if (row->pos[1] < old_pos_y() - speed * tick_dt) {
                flag = 0;
                row->pos[1] = old_pos_y() - speed * tick_dt;
            }
            unk_80152740 = speed;
        }
        row2->pos[0] = 1.5e2f;
        row2->pos[1] = (row->pos[1] * 31.0f) / 3.0e1f;
        row2->pos[2] = 3.1e2f;
        mat3_tilt_x(row->ang - 1.5707964f, (f32 (*)[3])(row->mat));
        mat3_tilt_x(row2->ang - 1.5707964f, (f32 (*)[3])(row2->mat));
        if (1.5707964f < row->ang)
            name = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)nat_ptr(0x80121048u), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1));
        else
            name = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)nat_ptr(0x80121058u), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1));
        pp_scene_node_tex_set((s16)row->handle, name, -1);
        pp_scene_node_tex_set((s16)row2->handle, name, -1);
        if (1.4e2f < row->pos[1] || row->pos[1] < -1.6e2f)
            row->alpha = 0;
        else if (1.0e2f < row->pos[1])
            row->alpha = pp_f2i_u8(255.0f - ((row->pos[1] - 1.0e2f) * 255.0f) / 4.0e1f);
        else if (row->pos[1] < -1.2e2f)
            row->alpha = pp_f2i_u8(255.0f - ((-1.2e2f - row->pos[1]) * 255.0f) / 4.0e1f);
        else
            row->alpha = 255;
        color = (color & ~0xFFu) | row->alpha;
        row2->alpha = (u8)(color & 0xFFu);
        NAT_AT(models, (s16)row->handle).v3C = color;
        NAT_AT(models, (s16)row2->handle).v3C = color;
        if (NAT_AT(options_menu_rows, i).enabled == 0) {
            scene_node_hide(row->handle, 0, 15);
            scene_node_hide(row2->handle, 0, 15);
            row->alpha = 0;
        } else {
            if ((color & 0xFFu) == 0) {
                scene_node_hide(row->handle, 0, 15);
                scene_node_hide(row2->handle, 0, 15);
            } else {
                scene_node_show(row->handle, 0, 15);
                scene_node_show(row2->handle, 0, 15);
            }
            yi = (s32)((f32)yi - 4.0e1f);
        }
    }
    if (flag == 1)
        unk_80152740 = 0.0f;
    options_menu.snap = 0;
}

PPRet pp_thunk_options_menu_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_anim();
    return r;
}
const PPPortInfo pp_info_options_menu_anim = { "options_menu_anim", 0x800DA2C0u, "", 'v', 32, pp_thunk_options_menu_anim, 'g' };
