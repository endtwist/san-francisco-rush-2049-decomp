/*
 * fe10_mainui — the controls board (name-entry board) of the players screen and of the race pause menu.
 *
 * fe_mainui_frame runs once per frame by the game loop while the players screen (0x20) runs and in the race states. It sets up the per-player boards
 * (fe_mainui_setup), clears and closes them (fe_mainui_clear, fe_mainui_close) and runs each active board (fe_mainui_board: the cursor over the 12 columns
 * of the player's control configuration, taking its input from the player records and the profile slots).
 *
 * ROM: 0x800D91A0 (3860 bytes)  fe_mainui_frame
 * ROM: 0x800D816C (2796 bytes)  fe_mainui_board
 * ROM: 0x800D8C58 (1024 bytes)  fe_mainui_setup
 * ROM: 0x800D7D40 (132 bytes)  fe_mainui_clear
 * ROM: 0x800D7DC4 (196 bytes)  fe_mainui_close
 *
 * Native: the board of a player is 17 ResultsRow of results_rows (rows 0 .. 11 the columns, 12 the setting's second object, 13 the title, 14 the board itself:
 * its angle spins, matrix and position are rebuilt each frame, 15 the cursor, 16 the arrow), laid out by board_layout; the control rows are ctrl_config[port]
 * and the profile slot of a player is players[i].profile->object (the default slot of the port while it has none); the descriptor tables of the board's
 * background are board_blits_*; the callees take typed pointers, the data words of the original are literals.
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"

void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_hide(s32 node, s32 mode, u32 views);
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);
void mat3_copy(const f32 *src, f32 *dst);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
UiBox *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDesc *mblit, s16 nblits);
void RemoveBlit(Blit *blit);
void pp_mainui_ncols_update(void);
s32 pp_mainui_column_enabled(s32 arg0);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_profile_controls_default(s8 *controls);
typedef struct ControlRows { s8 b[50]; } ControlRows;     /* the five binding rows of ten kinds (ctrl_map_entry_valid) */
s32 ctrl_map_entry_valid(s8 car, const ControlRows *rows);
void pp_menu_input_sound_play(s32 arg0);
void pp_controls_map_apply(s32 mode);
void pp_ui_boxes_release_all(s32 arg0);
void pp_pause_panel_setup(s32 kind);
void pp_view_records_reset_all(void);

void fe_mainui_board(s32 player);
void fe_mainui_setup(s32 player);
void fe_mainui_clear(s32 player);
void fe_mainui_close(void);

#define PLAYERS 4
#define BOARD_ROWS 17
#define COLUMNS 12
#define COLUMN_SPACER 8                   /* the column that is never shown */
#define COLUMN_SETTING 10                 /* the column of the controller setting (its row has a second object, row 12) */
#define COLUMN_RESET 11                   /* the column that resets the bindings */
#define ROW_SETTING_EXTRA 12
#define ROW_TITLE 13
#define ROW_BOARD 14
#define ROW_CURSOR 15
#define ROW_ARROW 16
#define RACE_MASK 0x7C03FFFEu             /* gstate bits of the race and the in-race menus */
#define PORT_NONE 5
#define TWO_PI 6.2831855f
#define HALF_PI 1.5707964f
#define FOUR_PI 12.566371f
#define PI_F 3.1415927f
#define BOARD_SCALE 0.4f
#define TINT_WHITE 0xFFFFFFFFu

static const f32 identity[3][3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

/* the resource object of each row kind (the three first are the buttons of the columns) */
static const char *const KIND_OBJECT[11] = {
    "BUTTON_S2G1", "BUTTON_S3G1", "BUTTON_S2G1", "CURSORG1", "AB_BUTTONG1", "ARROW_BGG1",
    "ARROW_FGG1", "BAR_BGG1", "BAR_FGG1", "BUTTON_S1G1", "BUTTON_S0G1",
};

/* The blocks of the model that are shared with converted files outside this unit and keep their generated names: the column cursor, the board-active
 * byte, the board-built word and the duplicate marks. */
static s16 *cursor(s32 p) { return &NAT_AT(player_board_cursor, p); }
static s8 *board_active(s32 p) { return &NAT_AT(player_board_active, p); }
static u32 *board_built(s32 p) { return &NAT_AT(player_board_built, p); }
/* the duplicate mark of column c of player p: the marks are ten a player, a column past the tenth reads the next player's first marks */
static s8 mark_get(s32 p, s32 c)
{
    s32 flat = p * 10 + c;

    return flat < 40 ? NAT_AT(player_board_marks, flat / 10).on[flat % 10] : 0;
}
static void mark_set(s32 p, s32 c, s8 v) { NAT_AT(player_board_marks, p).on[NAT_IDX(c, 10)] = v; }

static ResultsRow *board_row(s32 p, s32 k) { return &NAT_AT(results_rows, NAT_IDX(p, PLAYERS) * BOARD_ROWS + NAT_IDX(k, BOARD_ROWS)); }
static f32 (*mat(ResultsRow *row))[3] { return (f32 (*)[3])row->mat; }
static s8 last_slot(void) { return (s8)(lang.language - 1); }

static void node_tex_set(const ResultsRow *row, NlTexture *texture)
{
    pp_scene_node_tex_set((s16)row->handle, texture, -1);
}

/* the texture a resource name names, in the current language's bank */
static NlTexture *find_texture(const char *name)
{
    s16 id;

    return (NlTexture *)pp_MBOX_FindTexture_Err(name, &id, 0, last_slot(), 1);
}

/* the profile slot a player's bindings come from: its own, else the default slot of its port */
static ProfileSlot *player_slot(const PlayerRec *rec)
{
    return rec->profile != NULL ? rec->profile->object : NAT_AT(default_car, rec->port).object;
}

/* whether the cursor of player p may stand on column c: a shown column, and column 10 only with a rumble pak in the port */
static int col_ok(s32 p, s32 c)
{
    if (pp_mainui_column_enabled(c) == 0)
        return 0;
    if (NAT_AT(paks, NAT_AT(players, p).port).rumble_pak != 0)
        return 1;
    return *cursor(p) != COLUMN_SETTING;
}

/* move the cursor by d (wrap 0..11) until col_ok; with marks shown (dup == 1) a column without a mark is skipped (except 11) */
static void cursor_step(s32 p, s32 d)
{
    for (;;) {
        s32 marks_shown = NAT_AT(has_duplicates, p);
        s32 col;

        *cursor(p) = (s16)(*cursor(p) + d);
        col = *cursor(p);
        if (d > 0) {
            if (col >= COLUMNS) {
                *cursor(p) = 0;
                col = *cursor(p);
            }
        } else if (col < 0) {
            *cursor(p) = COLUMN_RESET;
            col = *cursor(p);
        }
        if (marks_shown == 1 && mark_get(p, col) == 0 && col != COLUMN_RESET)
            continue;
        if (col_ok(p, col))
            return;
    }
}

/* the alpha of a row at height y inside the window [bottom, top], ramping over `ramp` at each edge */
static u8 row_alpha(f32 y, f32 top, f32 bottom, f32 ramp)
{
    if (top + ramp < y)
        return 0;
    if (y < bottom - ramp)
        return 0;
    if (top < y)
        return pp_f2i_u8(255.0f - (y - top) * 255.0f / ramp);
    if (y < bottom)
        return pp_f2i_u8(255.0f - (bottom - y) * 255.0f / ramp);
    return 0xFF;
}

/* a slide speed raised to follow the distance still to go, clamped to a range scaled by the layout */
static f32 slide_speed(f32 distance_rate, f32 scale)
{
    f32 hi = 540.0f * scale;
    f32 lo = 180.0f * scale;
    f32 speed = distance_rate;

    if (!(speed < hi))
        speed = hi;
    if (!(lo < speed))
        speed = lo;
    return speed;
}

void fe_mainui_frame(void)
{
    s32 n;
    s32 i;

    if (mainui_ready == 0) {
        if (gstate & RACE_MASK) {
            s32 none_active = 1;

            n = nplayers;
            for (i = 0; i < n; i++)
                if (*board_active(i) == 1)
                    none_active = 0;
            if (none_active == 1)
                return;
        } else {
            n = nplayers;
            if (n > 0) {
                s32 k = 0;

                do {
                    const ResultsLayout *box_rect = &NAT_AT(results_layout, (n - 1) * 4 + k);

                    pp_ui_box_create(box_rect->box_x, box_rect->y, box_rect->width + box_rect->box_x, box_rect->height + box_rect->y, 0xB0, 0, 0, 0);
                    n = nplayers;
                    k++;
                } while (k < n);
            }
            if (n < PLAYERS)
                for (i = n; i < PLAYERS; i++)
                    NAT_AT(shown, i) = 0;
        }
        pp_mainui_ncols_update();
        if (gstate & RACE_MASK)
            mainui_blit = pp_NewMultiBlit(0, 0, board_blits_race, 0x51);
        else if (nplayers == 1)
            mainui_blit = pp_NewMultiBlit(0, 0, board_blits_solo, 0x15);
        else
            mainui_blit = pp_NewMultiBlit(0, 0, board_blits_multi, 0x29);
        n = nplayers;
        board_layout.unit = 1.0f;
        if (n == 1) {
            board_layout.scale = 0.9f;
            board_layout.pitch = 40.0f;
            board_layout.x0 = 0.0f;
            board_layout.top = 120.0f;
        } else if (n == 2) {
            board_layout.scale = 1.3f;
            board_layout.pitch = 40.0f;
            board_layout.x0 = 0.0f;
            board_layout.top = 95.0f;
        } else {
            board_layout.scale = 1.3f;
            board_layout.pitch = 40.0f;
            board_layout.x0 = -30.0f;
            board_layout.top = 95.0f;
        }
        board_layout.bottom = -120.0f;
        board_layout.depth = 300.0f;
        board_layout.dist = 225.0f;
        mainui_done = 0;
        mainui_ready = 1;
    }

    for (i = 0; i < PLAYERS; i++) {
        const PlayerRec *rec = &players[i];
        s32 port = rec->port;
        s8 *ctrl;
        s16 *top;
        s32 last = 0;
        s32 enabled = 0;
        s32 closeq = 0;
        s32 col, cursor_col, top_now, top_limit;

        if (port == PORT_NONE)
            continue;
        if (*board_active(i) == 0) {
            if ((gstate & 0x7C0000u) == 0)
                continue;
            if ((rec->edge & 2) == 0)
                continue;
            *board_active(i) = 1;
            continue;
        }
        top = &NAT_AT(results_scroll, i).position;
        if (NAT_AT(shown, i) == 0) {
            *cursor(i) = 0;
            *top = 0;
            for (col = 0; col < 10; col++)
                mark_set(i, col, 0);
            NAT_AT(has_duplicates, i) = 0;
            memcpy(NAT_AT(ctrl_config, port).values, player_slot(rec)->ctrl, 10);
            if (gstate & RACE_MASK)
                fe_mainui_setup(i);
        }
        fe_mainui_board(i);
        ctrl = NAT_AT(ctrl_config, rec->port).values;
        cursor_col = *cursor(i);
        /* the cursor on a valid column */
        if ((NAT_AT(has_duplicates, i) == 1 && mark_get(i, cursor_col) == 0 && cursor_col != COLUMN_RESET) || !col_ok(i, cursor_col))
            cursor_step(i, 1);
        if (rec->edge & 0x400) {
            pp_snd_play(0x28, 0, 1, 0);
            cursor_step(i, -1);
        }
        if (rec->edge & 0x800) {
            pp_snd_play(0x27, 0, 1, 0);
            cursor_step(i, 1);
        }
        /* scroll: the column where ncols shown columns end, counted from the right */
        col = 11;
        for (;;) {
            if (pp_mainui_column_enabled(col) != 0) {
                enabled++;
                if (enabled == ncols) {
                    last = col;
                    break;
                }
            }
            col--;
            if (col < 0)
                break;
        }
        enabled = 0;
        cursor_col = *cursor(i);
        col = 0;
        if (cursor_col > 0) {
            do {
                if (pp_mainui_column_enabled(col) != 0)
                    enabled++;
                cursor_col = *cursor(i);
                col++;
            } while (col < cursor_col);
            col = 0;
        }
        top_now = *top;
        top_limit = enabled - ncols + 2;
        if (top_now < top_limit) {
            *top = (s16)top_limit;
            top_now = *top;
        }
        top_limit = enabled - 1;
        if (top_limit < top_now) {
            *top = (s16)top_limit;
            top_now = *top;
        }
        if (last < top_now) {
            top_now = last;
            *top = (s16)last;
        }
        if (top_now < 0)
            *top = 0;
        /* the edit */
        if (cursor_col == COLUMN_RESET) {
            if (rec->edge & 2) {
                pp_snd_play(0x2B, 0, 1, 0);
                pp_profile_controls_default(ctrl);
            }
        } else {
            u32 e = rec->edge;

            if (e & 0x1000) {
                pp_snd_play(0x29, 0, 1, 0);
                if (*cursor(i) == COLUMN_SETTING) {
                    ProfileSlot *slot = rec->profile->object;
                    s32 v = (s8)(slot->ctrl[10] - 1);

                    if (v < 0)
                        v = 2;
                    slot->ctrl[10] = (u8)v;
                } else {
                    do {
                        ctrl[*cursor(i)] = (s8)(ctrl[*cursor(i)] - 1);
                        if (ctrl[*cursor(i)] < 0)
                            ctrl[*cursor(i)] = 0x19;
                    } while (ctrl_map_entry_valid((s8)i, (const ControlRows *)ctrl_config) == 0);
                }
            } else if (e & 0x2000) {
                pp_snd_play(0x2C, 0, 1, 0);
                if (*cursor(i) == COLUMN_SETTING) {
                    ProfileSlot *slot = rec->profile->object;
                    s32 v = (s8)(slot->ctrl[10] + 1);

                    if (v >= 3)
                        v = 0;
                    slot->ctrl[10] = (u8)v;
                } else {
                    do {
                        ctrl[*cursor(i)] = (s8)(ctrl[*cursor(i)] + 1);
                        if (ctrl[*cursor(i)] >= 0x1A)
                            ctrl[*cursor(i)] = 0;
                    } while (ctrl_map_entry_valid((s8)i, (const ControlRows *)ctrl_config) == 0);
                }
            }
        }
        /* duplicate bindings (8 ~ 0x15, 9 ~ 0x16; 0x13 / 0x19 never count) */
        NAT_AT(has_duplicates, i) = 0;
        for (col = 0; col < 10; col++)
            mark_set(i, col, 0);
        for (col = 0; col < 9; col++) {
            s32 k;

            for (k = col + 1; k != 10; k++) {
                s32 c0 = ctrl[col], c1 = ctrl[k];
                int same = c0 == c1 || (c0 == 0x15 && c1 == 8) || (c0 == 8 && c1 == 0x15) || (c0 == 0x16 && c1 == 9) || (c0 == 9 && c1 == 0x16);

                if (!same || c0 == 0x13 || c0 == 0x19)
                    continue;
                mark_set(i, col, 1);
                mark_set(i, k, 1);
                NAT_AT(has_duplicates, i) = 1;
            }
        }
        /* closing */
        if (gstate & RACE_MASK) {
            const default_car_t *c = rec->profile;

            if (c != NULL) {
                const PakNoteHandle *o = c->object->note;

                if (o != NULL && NAT_AT(paks, o->note->port).enabled == 0)
                    closeq = 1;
            }
        }
        if (closeq != 0) {
            *board_active(i) = 0;
            fe_mainui_clear(i);
            mainui_done = 2;
        } else {
            u32 e = rec->edge;

            if (e & 5) {
                s32 duplicate = 0;

                for (col = 0; col != 10; col++)
                    if (mark_get(i, col) == 1)
                        duplicate = 1;
                if (duplicate == 1) {
                    pp_snd_play(0x2A, 0, 1, 0);
                } else {
                    s32 k = rec->port;

                    pp_menu_input_sound_play((s32)e);
                    if (k != PORT_NONE) {
                        if (memcmp(NAT_AT(ctrl_config, k).values, player_slot(rec)->ctrl, 10) != 0)
                            NAT_AT(controls_changed, k) = 1;
                    }
                    pp_controls_map_apply(0);
                    *board_active(i) = 0;
                    fe_mainui_clear(i);
                    mainui_done = 2;
                }
            }
        }
        NAT_AT(shown, i) = (u8)*board_active(i);
    }
    n = nplayers;
    for (i = 0; i < n; i++)
        if (*board_active(i) == 1)
            mainui_done = 0;
    if (abort_flag == 0 && mainui_done == 0)
        return;
    fe_mainui_close();
    if ((gstate & RACE_MASK) == 0) {
        pp_ui_boxes_release_all(0);
        pp_pause_panel_setup(1);
    }
}

/* the board update of player p: spins and eases the board, lays the twelve columns out down the list and sets each row's texture, alpha and shown state */
void fe_mainui_board(s32 player)
{
    s32 p = (s8)player;
    u32 tint = TINT_WHITE;
    u8 settled = 1;
    s32 cnt = 0, before = 0;
    s32 c;
    f32 gaps, window, before_f, anchor_y, row_y, scale;
    f32 tilt, rate, level_min, level_max;
    f32 prev_pos[3];
    s32 k;

    if (*board_built(p) == 0)
        return;
    for (c = 0; c != COLUMNS; c++) {
        if (c == COLUMN_SPACER)
            continue;
        cnt++;
        if (c < *cursor(p))
            before++;
    }
    gaps = (f32)(cnt - 1);
    scale = board_layout.scale;
    {
        f32 top = board_layout.top;
        f32 pitch = board_layout.pitch;
        f32 span = gaps * pitch;
        f32 scaled_span = span * scale;

        window = top - board_layout.bottom;
        before_f = (f32)before;
        if (window < scaled_span)
            anchor_y = top - before_f * window / gaps;
        else
            anchor_y = top - before_f * pitch * scale;
    }
    {
        ResultsRow *body = board_row(p, ROW_BOARD);
        f32 period = TWO_PI;
        f32 angle;
        f32 dist, depth, x_proj, x_shift, y_proj;

        memcpy(prev_pos, body->pos, sizeof prev_pos);
        body->ang = body->ang + period * tick_dt;
        angle = body->ang;
        if (period < angle)
            body->ang = angle - period;
        dist = board_layout.dist;
        depth = board_layout.depth;
        scale = board_layout.scale;
        x_proj = board_layout.x0 * dist;
        x_shift = -110.0f * scale;
        y_proj = anchor_y * dist;
        body->pos[2] = dist;
        body->pos[0] = x_proj / depth + x_shift;
        body->pos[1] = y_proj / depth;
        if (NAT_AT(board_snap, p) == 0) {
            f32 *speed = &NAT_AT(board_slide_speed, p);
            f32 old_y = prev_pos[1];
            f32 new_y = body->pos[1];
            f32 distance = fabsf(new_y - old_y);
            f32 cur_speed = *speed;

            if (cur_speed < distance * 60.0f * scale / 10.0f) {
                cur_speed = slide_speed(distance * 60.0f * scale / 10.0f, scale);
                *speed = cur_speed;
            }
            if (cur_speed * tick_dt + old_y < new_y)
                body->pos[1] = cur_speed * tick_dt + old_y;
            else if (new_y < old_y - cur_speed * tick_dt)
                body->pos[1] = old_y - cur_speed * tick_dt;
            else
                *speed = 180.0f * scale;
        }
        mat3_scale(identity, mat(body), scale * BOARD_SCALE);
        mat3_turn_z(body->ang, mat(body));
        tilt = HALF_PI;
        mat3_tilt_x(tilt, mat(body));
    }
    row_y = before_f * board_layout.pitch * board_layout.scale + anchor_y;
    rate = FOUR_PI;
    level_min = 0.0f;
    level_max = PI_F;
    for (k = 0; k != COLUMNS; k++) {
        ResultsRow *e = board_row(p, k);
        int lit = 1, vis = 1;
        NlTexture *texture;
        f32 cur;
        s32 column = k;
        u32 obj;

        if (column == *cursor(p)) {
            cur = e->ang;
            if (cur < level_max) {
                e->ang = cur + rate * tick_dt;
                cur = e->ang;
            }
            if (level_max < cur)
                e->ang = level_max;
            if (NAT_AT(board_snap, p) != 0)
                e->ang = level_max;
        } else {
            cur = e->ang;
            if (level_min < cur) {
                e->ang = cur - rate * tick_dt;
                cur = e->ang;
            }
            if (cur < level_min)
                e->ang = level_min;
            if (NAT_AT(board_snap, p) != 0)
                e->ang = level_min;
        }
        memcpy(prev_pos, e->pos, sizeof prev_pos);
        scale = board_layout.scale;
        e->pos[1] = row_y;
        e->pos[0] = -40.0f * scale + board_layout.x0;
        e->pos[2] = board_layout.depth;
        if (column == COLUMN_SETTING)
            e->pos[0] = e->pos[0] - 20.0f * scale;
        else if (column == COLUMN_RESET)
            e->pos[0] = e->pos[0] + 20.0f * scale;
        if (NAT_AT(board_snap, p) == 0) {
            f32 *speed = &NAT_AT(board_row_slide_speed, p);
            f32 old_y = prev_pos[1];
            f32 new_y = e->pos[1];
            f32 distance = fabsf(new_y - old_y);
            f32 cur_speed = *speed;

            if (cur_speed < distance * 60.0f / 10.0f) {
                cur_speed = slide_speed(distance * 60.0f / 10.0f, scale);
                *speed = cur_speed;
            }
            if (cur_speed * tick_dt + old_y < new_y) {
                settled = 0;
                e->pos[1] = cur_speed * tick_dt + old_y;
            } else if (new_y < old_y - cur_speed * tick_dt) {
                settled = 0;
                e->pos[1] = old_y - cur_speed * tick_dt;
            }
        }
        mat3_scale(identity, mat(e), scale);
        mat3_tilt_x(e->ang - tilt, mat(e));
        texture = tilt < e->ang ? find_texture("BUTTON_SELECT") : find_texture("BUTTON");
        node_tex_set(e, texture);
        scale = board_layout.scale;
        e->alpha = row_alpha(e->pos[1], board_layout.top, board_layout.bottom, board_layout.pitch * scale);
        if (column == COLUMN_SPACER)
            lit = 0;
        if (lit == 0)
            e->alpha = 0;
        obj = (u32)e->handle;
        tint = (tint & 0xFFFFFF00u) | e->alpha;
        NAT_AT(models, (s16)obj).v3C = tint;
        if (column == COLUMN_SETTING) {
            ResultsRow *extra = board_row(p, ROW_SETTING_EXTRA);

            extra->pos[0] = e->pos[0];
            extra->pos[1] = e->pos[1];
            extra->pos[2] = e->pos[2];
            extra->pos[0] = extra->pos[0] + 180.0f * scale;
            mat3_scale(identity, mat(extra), scale);
            mat3_tilt_x(e->ang - tilt, mat(extra));
            node_tex_set(extra, texture);
            NAT_AT(models, (s16)extra->handle).v3C = tint;
            obj = (u32)e->handle;
        }
        if (column == COLUMN_SPACER)
            vis = 0;
        if (vis == 0 || e->alpha == 0) {
            scene_node_hide((s32)obj, 1, 15);
            if (column == COLUMN_SETTING)
                scene_node_hide(board_row(p, ROW_SETTING_EXTRA)->handle, 1, 15);
            if (vis == 0)
                continue;
        } else {
            u32 m = 1u << (p & 31);

            scene_node_show((s32)obj, 0, m);
            if (column == COLUMN_SETTING)
                scene_node_show(board_row(p, ROW_SETTING_EXTRA)->handle, 0, m);
        }
        row_y = row_y - board_layout.pitch * board_layout.scale;
    }
    if (settled == 1)
        NAT_AT(board_row_slide_speed, p) = level_min;
    NAT_AT(board_snap, p) = 0;
}

/* build the board objects of player p: a scene node for each row still without one, the textures and positions of the title, cursor and arrow rows */
void fe_mainui_setup(s32 player)
{
    s32 p = (s8)player;
    u32 tint = TINT_WHITE;
    ResultsRow *title, *pointer, *arrow, *body;
    f32 tilt, unit, x, y, depth;
    s32 k;

    for (k = 0; k != BOARD_ROWS; k++) {
        ResultsRow *row = board_row(p, k);
        u32 m = 1u << ((u32)p & 31);
        s32 s, h;
        s32 id;
        s32 fl;

        if (row->handle != -1)
            continue;
        mat3_copy(&identity[0][0], row->mat);
        s = pp_res_record_find_by_name((const u8 *)NAT_AT(KIND_OBJECT, row->kind), 0, last_slot(), 1);
        id = row->kind;
        fl = id == 0 || id == 1 || id == 2 || id == 9 || id == 10 ? 0x42000 : 0;
        h = scene_node_create(s, (Xform *)row->mat, -1, fl);
        row->handle = h;
        NAT_AT(models, h).v3C = tint;
        scene_node_hide(h, 1, 15);
        scene_node_show(row->handle, 0, m);
    }
    title = board_row(p, ROW_TITLE);
    node_tex_set(title, find_texture("BUTTON_TITLE"));
    mat3_copy(&identity[0][0], title->mat);
    tilt = -HALF_PI;
    mat3_tilt_x(tilt, mat(title));
    title->pos[0] = 0.0f;
    if (nplayers >= 2)
        title->pos[1] = 105.0f;
    else
        title->pos[1] = 115.0f;
    unit = 1.0f;
    x = title->pos[0] * unit;
    y = title->pos[1] * unit;
    title->pos[0] = x;
    title->pos[1] = y;
    title->pos[2] = 200.0f * unit;
    body = board_row(p, ROW_BOARD);
    node_tex_set(body, find_texture("CURSOR"));
    pointer = board_row(p, ROW_CURSOR);
    node_tex_set(pointer, find_texture("B1"));
    mat3_copy(&identity[0][0], pointer->mat);
    mat3_tilt_x(tilt, mat(pointer));
    pointer->pos[0] = -75.1f;
    if (nplayers >= 2)
        pointer->pos[1] = 50.2f;
    else
        pointer->pos[1] = 55.2f;
    x = pointer->pos[0] * unit;
    y = pointer->pos[1] * unit;
    depth = 100.0f * unit;
    pointer->pos[0] = x;
    pointer->pos[1] = y;
    pointer->pos[2] = depth;
    mat3_scale((const f32 (*)[3])mat(pointer), mat(pointer), 0.5f);
    arrow = board_row(p, ROW_ARROW);
    mat3_copy(&identity[0][0], arrow->mat);
    mat3_tilt_x(tilt, mat(arrow));
    arrow->pos[0] = -87.1f;
    if (nplayers >= 2)
        arrow->pos[1] = 50.2f;
    else
        arrow->pos[1] = 55.2f;
    x = arrow->pos[0] * unit;
    y = arrow->pos[1] * unit;
    arrow->pos[2] = depth;
    arrow->pos[0] = x;
    arrow->pos[1] = y;
    *board_built(p) = 1;
    NAT_AT(board_snap, p) = 1;
    pp_view_records_reset_all();
}

/* release the 17 row objects of player p's board (the board is no longer built) */
void fe_mainui_clear(s32 player)
{
    s32 p = (s8)player;
    s32 k;

    for (k = 0; k != BOARD_ROWS; k++) {
        ResultsRow *row = board_row(p, k);
        s32 h = row->handle;

        if (h == -1)
            continue;
        scene_node_free((s16)h, 0, 0);
        row->handle = -1;
    }
    *board_built(p) = 0;
}

/* close every board, stop the board sound, set up = 0 */
void fe_mainui_close(void)
{
    s32 i;

    for (i = 0; i != PLAYERS; i++) {
        *board_active(i) = 0;
        NAT_AT(shown, i) = 0;
        fe_mainui_clear((s8)i);
    }
    if (mainui_blit != NULL) {
        RemoveBlit(mainui_blit);
        mainui_blit = NULL;
    }
    mainui_ready = 0;
}
