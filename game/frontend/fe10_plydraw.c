/*
 * fe10_plydraw — draws one player's panel of the players screen (front-end state 0x20).
 *
 * Called once per player per frame by the players screen. When the player's panel is not built it returns. In sub-states 1 and 3 (and 4 while a dialog or a name
 * is pending) it shows or hides rows by sub-state; in 2, 5, 6 and 7 it hides them all; otherwise it spins and eases the panel towards its target, eases the highlight
 * angle of the 14 list rows (the cursor row, unless confirmed, rises to its maximum), lays the rows out down the list, and sets each row's texture, alpha (full
 * inside the window, ramped at the edges) and shown state, plus the cursor markers (rows 14 and 15).
 *
 * ROM: 0x80394DD8 (4156 bytes)  fe_players_draw
 *
 * Native: the panel of a player is players_panels[p], 22 rows of ResultsRow (row 17 is the panel itself: its angle spins, its matrix is rebuilt and its position is
 * eased), the layout of the list is players_layout, the per-player state is the arrays panel_built, player_substate, panel_snap and the rest of the spec; the
 * callees take typed pointers (the row's matrix, a local colour word), the constants of the original's data words are literals.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_idx.h"
#include <math.h>
#include <string.h>
#undef scene_node_hide
#undef scene_node_show

void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_hide(s32 node, s32 mode, u32 views);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);
void scene_node_color_set(s16 index, const u32 *color);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
void fe_players_draw(s32 player);

#define PANEL_ROWS 22
#define LIST_ROWS 14
#define ROW_CURSOR_A 14                   /* the cursor marker beside the list (highlight, position and alpha of its own) */
#define ROW_CURSOR_B 15
#define ROW_PANEL 17                      /* the panel: angle, matrix and position of the whole list */
#define TWO_PI 6.2831855f
#define HALF_PI 1.5707964f
#define HIGHLIGHT_MAX 3.1415927f          /* the highlight angle of a fully lit row */
#define HIGHLIGHT_RATE 12.566371f         /* radians a second the highlight moves */
#define PANEL_SCALE 0.4f
#define TINT_WHITE 0xFFFFFFFFu            /* the base colour word of the rows */

static const f32 identity[3][3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

static f32 (*mat(ResultsRow *row))[3] { return (f32 (*)[3])row->mat; }

static void show(s32 node, u32 views) { scene_node_show(node, 0, views); }
static void hide(s32 node) { scene_node_hide(node, 1, 0xF); }

/* the texture a row draws with: the resource "BUTTON_SELECT" while the row is tilted past flat, else "BUTTON" */
static void *button_texture(int selected)
{
    s16 id;

    return pp_MBOX_FindTexture_Err(selected ? "BUTTON_SELECT" : "BUTTON", &id, 0, (s8)(lang.language - 1), 1);
}

static void set_texture(ResultsRow *row, const void *texture)
{
    pp_scene_node_tex_set((s16)row->handle, (NlTexture *)texture, -1);
}

/* sets the sub-state's row visibility: the rows named by the mask are shown to the player's view, the others hidden */
static void rows_show_hide(ResultsRow *rows, u32 views, const u8 *shown)
{
    s32 k;

    for (k = 0; k < PANEL_ROWS; k++) {
        if (shown[k])
            show(rows[k].handle, views);
        else
            hide(rows[k].handle);
    }
}

/* the alpha of a row at height y inside the window [bottom, top] with a ramp of one pitch at either edge */
static u8 row_alpha(f32 y, f32 top, f32 bottom, f32 ramp)
{
    if (top + ramp < y)
        return 0;
    if (y < bottom - ramp)
        return 0;
    if (top < y)
        return pp_f2i_u8(255.0f - ((y - top) * 255.0f) / ramp);
    if (y < bottom)
        return pp_f2i_u8(255.0f - ((bottom - y) * 255.0f) / ramp);
    return 0xFF;
}

/* eases a slide speed: raised to follow the distance still to go (clamped to a range scaled by the layout), kept when the distance is smaller */
static f32 slide_speed(f32 speed, f32 distance_rate, f32 scale)
{
    if (speed < distance_rate) {
        f32 hi = 540.0f * scale;
        f32 lo = 180.0f * scale;

        speed = distance_rate;
        if (!(speed < hi))
            speed = hi;
        if (!(lo < speed))
            speed = lo;
    }
    return speed;
}

void fe_players_draw(s32 player)
{
    static const u8 shown_sub1[PANEL_ROWS] = { [16] = 1, [20] = 1, [21] = 1 };
    static const u8 shown_sub3[PANEL_ROWS] = { [16] = 1, [18] = 1, [19] = 1, [20] = 1, [21] = 1 };
    static const u8 shown_none[PANEL_ROWS] = { 0 };
    static const u8 shown_all[PANEL_ROWS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    s32 p = (s8)(u8)player;
    PlayersPanel *panel = &NAT_AT(players_panels, p);
    ResultsRow *rows = panel->rows;
    u32 views = 1u << p;
    u32 tint = TINT_WHITE;
    u8 settled = 1;
    u32 substate;
    s32 cnt;
    f32 f2, pitch, scale, height, list_top, count_f;
    f32 prev_pos[3];
    f32 panel_y_prev;
    f32 step;
    s32 k;

    if (panel_built[NAT_IDX(p, 4)] == 0)
        return;
    substate = player_substate[p];
    if (substate == 1) {
        rows_show_hide(rows, views, shown_sub1);
        return;
    }
    if (substate == 3 || (substate == 4 && (dialog_open[p] == 1 || name_pending[p] == 1))) {
        rows_show_hide(rows, views, shown_sub3);
        return;
    }
    if (substate == 2 || substate == 5 || substate == 6 || substate == 7) {
        rows_show_hide(rows, views, shown_none);
        return;
    }

    /* the list */
    rows_show_hide(rows, views, shown_all);
    substate = player_substate[p];
    cnt = 0;
    if (substate == 0) {
        s32 n = cursor_row[p];

        for (k = 0; k < n; k++)
            if (NAT_AT(rows_enabled, p * LIST_ROWS + k) != 0)
                cnt++;
    } else if (substate == 4) {
        s32 n = car_row[p];

        for (k = 0; k < n; k++)
            if (NAT_AT(rows_enabled, p * LIST_ROWS + k) != 0)
                cnt++;
    }
    scale = players_layout.scale;
    pitch = players_layout.pitch;
    f2 = (f32)(rows_visible[p] - 1);
    height = players_layout.top - players_layout.bottom;
    count_f = (f32)cnt;
    if (height < (f2 * pitch) * scale)
        list_top = players_layout.top - (count_f * height) / f2;
    else
        list_top = players_layout.top - (count_f * pitch) * scale;

    /* the panel itself: spins, then eases towards its target position */
    {
        ResultsRow *body = &rows[ROW_PANEL];

        memcpy(prev_pos, body->pos, sizeof prev_pos);
        panel_y_prev = prev_pos[1];
        step = TWO_PI;
        body->ang = body->ang + step * tick_dt;
        if (step < body->ang)
            body->ang = body->ang - step;
        memcpy(body->mat, identity, sizeof body->mat);
        {
            f32 dist = players_layout.dist, depth = players_layout.depth;
            f32 x = (players_layout.x0 * dist) / depth + -165.0f * scale;

            body->pos[2] = dist;
            body->pos[0] = x;
            body->pos[1] = (list_top * dist) / depth;
            if (panel_snap[p] == 0) {
                f32 target = body->pos[1];
                f32 d = fabsf(target - panel_y_prev);
                f32 s = panel_slide_speed[p];

                if (s < ((d * 60.0f) * scale) / 10.0f) {
                    s = slide_speed(s, ((d * 60.0f) * scale) / 10.0f, scale);
                    panel_slide_speed[p] = s;
                }
                if (s * tick_dt + panel_y_prev < target)
                    body->pos[1] = s * tick_dt + panel_y_prev;
                else if (target < panel_y_prev - s * tick_dt)
                    body->pos[1] = panel_y_prev - s * tick_dt;
                else
                    panel_slide_speed[p] = 180.0f * scale;
            }
        }
        mat3_turn_z(body->ang, mat(body));
        mat3_tilt_x(HALF_PI, mat(body));
        mat3_scale((const f32 (*)[3])mat(body), mat(body), scale * PANEL_SCALE);
    }
    {
        f32 flat = HALF_PI;
        f32 rate = HIGHLIGHT_RATE;
        f32 row_y = (count_f * players_layout.pitch) * scale + list_top;
        f32 zero = 0.0f;
        f32 max_highlight = HIGHLIGHT_MAX;
        void *texture = NULL;

        for (k = 0; k != LIST_ROWS; k++) {
            ResultsRow *e = &rows[k];
            s8 enabled = NAT_AT(rows_enabled, p * LIST_ROWS + k);
            int selected = 0;
            s32 ty;
            f32 h;

            substate = player_substate[p];
            if (substate == 0)
                selected = k == cursor_row[p];
            else if (substate == 4)
                selected = k == car_row[p];
            if (selected && confirmed[p] == 0) {
                h = e->ang;
                if (h < max_highlight)
                    h = h + rate * tick_dt;
                if (max_highlight < h)
                    h = max_highlight;
                if (panel_snap[p] != 0)
                    h = max_highlight;
                e->ang = h;
            } else {
                h = e->ang;
                if (zero < h)
                    h = h - rate * tick_dt;
                if (h < zero)
                    h = zero;
                if (panel_snap[p] != 0)
                    h = zero;
                e->ang = h;
            }
            memcpy(prev_pos, e->pos, sizeof prev_pos);
            ty = e->kind;
            if (ty == 9)
                e->pos[0] = zero * scale + players_layout.x0;
            else if (ty == 7)
                e->pos[0] = -80.0f * scale + players_layout.x0;
            else
                e->pos[0] = -120.0f * scale + players_layout.x0;
            e->pos[1] = row_y;
            e->pos[2] = players_layout.depth;
            if (panel_snap[p] == 0) {
                f32 from = prev_pos[1], y = e->pos[1];
                f32 d = fabsf(y - from);
                f32 s = row_slide_speed[p];

                if (s < (d * 60.0f) / 10.0f) {
                    s = slide_speed(s, (d * 60.0f) / 10.0f, scale);
                    row_slide_speed[p] = s;
                }
                if (s * tick_dt + from < y) {
                    settled = 0;
                    e->pos[1] = s * tick_dt + from;
                } else if (y < from - s * tick_dt) {
                    settled = 0;
                    e->pos[1] = from - s * tick_dt;
                }
            }
            mat3_scale(identity, mat(e), scale);
            mat3_tilt_x(e->ang - flat, mat(e));
            texture = button_texture(flat < e->ang);
            set_texture(e, texture);
            e->alpha = row_alpha(e->pos[1], players_layout.top, players_layout.bottom, players_layout.pitch * scale);
            if (enabled == 0)
                e->alpha = 0;
            tint = (tint & 0xFFFFFF00u) | e->alpha;
            scene_node_color_set((s16)e->handle, &tint);
            if (enabled != 0 && e->alpha != 0)
                show(e->handle, views);
            else
                hide(e->handle);
            if (k == 1) {
                ResultsRow *marker = &rows[ROW_CURSOR_B];

                marker->pos[0] = 160.0f * scale + players_layout.x0;
                marker->pos[1] = e->pos[1];
                marker->pos[2] = e->pos[2];
                marker->ang = e->ang;
                mat3_scale(identity, mat(marker), scale);
                mat3_tilt_x(marker->ang - flat, mat(marker));
                set_texture(marker, texture);
                marker->alpha = e->alpha;
                scene_node_color_set((s16)marker->handle, &tint);
                if (enabled != 0 && e->alpha != 0)
                    show(marker->handle, views);
                else
                    hide(marker->handle);
            } else {
                ResultsRow *marker = &rows[ROW_CURSOR_A];
                s32 cur = 0;
                int hidden = player_substate[p] != 0;

                if (!hidden) {
                    cur = cursor_row[p];
                    if (cur != 0 && (cur < 3 || !(cur < 11)))
                        hidden = 1;
                }
                if (hidden) {
                    marker->ang = zero;
                    hide(marker->handle);
                } else if (k == cur) {
                    marker->pos[0] = 120.0f * scale + players_layout.x0;
                    marker->pos[1] = e->pos[1];
                    marker->pos[2] = e->pos[2];
                    h = marker->ang;
                    if (confirmed[p] != 0) {
                        if (h < max_highlight)
                            h = h + rate * tick_dt;
                        if (max_highlight < h)
                            h = max_highlight;
                        if (panel_snap[p] != 0)
                            h = max_highlight;
                    } else {
                        if (zero < h)
                            h = h - rate * tick_dt;
                        if (h < zero)
                            h = zero;
                        if (panel_snap[p] != 0)
                            h = zero;
                    }
                    marker->ang = h;
                    mat3_scale(identity, mat(marker), scale);
                    mat3_tilt_x(marker->ang - flat, mat(marker));
                    texture = button_texture(flat < marker->ang);
                    set_texture(marker, texture);
                    marker->alpha = e->alpha;
                    scene_node_color_set((s16)marker->handle, &tint);
                    if (enabled != 0 && e->alpha != 0) {
                        show(marker->handle, views);
                    } else {
                        marker->ang = zero;
                        hide(marker->handle);
                    }
                }
            }
            if (enabled == 1)
                row_y = row_y - pitch * scale;
        }
    }
    if (settled == 1)
        row_slide_speed[p] = 0.0f;
    panel_snap[p] = 0;
}

static PPRet t_plydraw(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    fe_players_draw((s32)a[0].v.i);
    return r;
}
static const PPPortInfo fe_players_draw_port = { "fe_players_draw", 0x80394DD8u, "i", 'v', 32, t_plydraw, 'A' };
const PPPortInfo *const fe10_plydraw_entries[] = { &fe_players_draw_port, NULL };
