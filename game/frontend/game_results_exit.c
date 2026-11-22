/*
 * game_results_exit — draws one player's results overlay.
 *
 * The player index is read as a byte from the caller's outgoing argument slot (sp+0). It draws the name and position text (text_ellipsize_to_width), then either the "continue" prompt (box drawn with
 * text_draw_wrapped) or the 12-row split-time table, with rows filtered by the float at +8 of each row and x positions scaled through title_pos_calc.
 *
 * ROM: 0x800FFDE8 (1916 bytes)
 * Native: the player is players[player] (its port is the byte at +1, the name the ProfileSlot its handle names), the camera record views[player], the 12 rows results_rows[player * 17 + i] (the slide-in
 * value `ang`, the screen position `pos`, whose z the dim curve takes, and the alpha) with the name and the rumble row anchored at rows 13 and 12; the prompt box is results_layout[(players - 1) * 4 + player] (the
 * halfwords the box code reads are the low halves of its x, y, width and height words); the strings are entries of the menu strings (lang_text.strings with the header halfwords 0x20 / 0x22 / 0x26,
 * nat_be16 / nat_be32) and of lang_text.strs; the name text is a 224-byte local array at its frame address (nat_frame_local) and the screen position of title_pos_calc a local s16 pair (NAT_CALL).
 * The four floats the original reads from the ROM (the scale of one player, the two row limits and the highlight limit) are compiled in.
 *
 * dc-const: 80112A9C=3F800000,80124840=3F32B8C2,8012483C=401C61AA,80124844=3FC90FDB   (the scale and the limits compiled in)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
void (screen_fade_set)(f32 amount);
void (screen_dim_curve_set)(f32 value);

void pp_game_results_exit(s32 arg);
void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);
void (title_pos_calc)(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

/* the original's frame is 0xE8 bytes: the name text at +0 (224 bytes) and the screen position of title_pos_calc (x, y halfwords) at +0xE0 */
#define FRAME_SIZE 0xE8u
#define TEXT_LEN 0xE0
#define OUT_SLOT NAT_FRAME_ADDR(FRAME_SIZE, 0xE0)

static const f32 SCALE_ONE_PLAYER = 1.0f;         /* ROM 0x80112A9C */
static const f32 ROW_LIMIT_LOW = 0.69813168f;     /* ROM 0x80124840: 40 degrees */
static const f32 ROW_LIMIT_HIGH = 2.44346094f;    /* ROM 0x8012483C: 140 degrees */
static const f32 HIGHLIGHT_LIMIT = 1.57079637f;   /* ROM 0x80124844: 90 degrees */

static void font_lock_set(u32 lock, s32 v)
{
    rom_osRecvMesg(lock, 0, 1);
    pp_text_font_set(v);
    rom_osSendMesg(lock, 0, 0);
}
static void w2_colour(s32 c) { pp_text_color_set(c); }
static void w2_text(s32 x, s32 y, u32 str)
{
    text_draw((s32)(s16)x, (s32)(s16)y, str);
}
static void w2_project(s32 player, const f32 *pos, s16 xy[2])
{
    const View *cam = &NAT_AT(views, player);

    NAT_CALL(title_pos_calc(player, nat_map_n64(pos), nat_map_n64(cam), 0, OUT_SLOT),
             (title_pos_calc)(player, pos, cam->rot_0, NULL, xy),
             nat_local_s16v(OUT_SLOT, xy, 2));
}
/* the entry of the menu strings table named by the header halfword at idx_off, `extra` bytes on */
static u32 w2_string(u32 idx_off, u32 extra)
{
    return nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, idx_off) * 4u + extra));
}

/* game_results_exit @ 0x800FFDE8: hand decompiled (wave2/loop) */
void pp_game_results_exit(s32 arg)
{
    u8 buf[TEXT_LEN + 1];
    u32 buf_addr;
    s16 out[2];
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    s32 player = (s8)arg;
    f32 scale = SCALE_ONE_PLAYER;
    const PlayerRec *rec;
    s8 flag;

    memset(buf, 0, sizeof buf);
    memset(out, 0, sizeof out);
    buf_addr = nat_frame_local(buf, TEXT_LEN, FRAME_SIZE, 0);
    NAT_LOAD_BYTES(buf_addr, buf, TEXT_LEN);
    if (nplayers >= 2)
        scale = scale * 0.5f;
    font_lock_set(lock, 0xB);
    rec = &NAT_AT(players, player);
    justify = 1;
    justify_v = 1;
    if (rec->port == 5)
        goto end;
    flag = NAT_AT(unk_8015418C, player);
    if (flag != 1 && (gstate & 0x7C0000u) == 0)
        goto end;
    {
        const ProfileSlot *slot = rec->handle_48->object;
        s32 x, y, width;

        w2_project(player, NAT_AT(results_rows, player * 17 + 13).pos, out);
        x = out[0];
        y = out[1];
        font_lock_set(lock, nplayers >= 2 ? 0xB : 0xD);
        w2_colour(1);
        width = nplayers == 1 ? 0x96 : 0x45;
        pp_text_ellipsize_to_width(buf, slot->name, (s16)width);
        w2_text(x, y, buf_addr);
        justify = 0;
        justify_v = 1;
        if (flag == 0) {
            if ((gstate & 0x7C0000u) != 0) {
                const ResultsLayout *box = &NAT_AT(results_layout, (nplayers - 1) * 4 + player);

                font_lock_set(lock, nplayers == 1 ? 0xA : 0xB);
                w2_colour(1);
                justify = 1;
                justify_v = 1;
                pp_text_draw_wrapped((s32)(s16)box->x, (s32)(s16)box->box_y, (s32)(s16)box->width, (s32)(s16)box->height, -1, 0, nat_str_entry(lang_text.strs, 0x98));
                justify_v = 3;
                justify = 0;
            }
            goto end;
        }
        font_lock_set(lock, nplayers == 1 ? 0xB : 0xC);
        {
            s32 i;

            for (i = 0; i != 12; i++) {
                const ResultsRow *row = &NAT_AT(results_rows, player * 17 + i);
                f32 k, d;
                u32 n;

                if (ROW_LIMIT_LOW < row->ang && row->ang < ROW_LIMIT_HIGH)
                    continue;
                n = row->alpha;
                if (n == 0)
                    continue;
                (screen_fade_set)((f32)n);
                (screen_dim_curve_set)(row->pos[2] - 10.0f);
                w2_project(player, row->pos, out);
                k = i == 10 ? 35.0f : i == 11 ? 55.0f : 45.0f;
                d = ((k * scale) * 300.0f) / board_layout.depth;
                x = pp_f2i_s32((f32)out[0] - d);
                y = out[1];
                text_80118E28.shadow_color_a = text_801146BC.menu_shadow_a;
                text_80118E28.shadow_color_b = text_801146BC.menu_shadow_b;
                if (row->ang < HIGHLIGHT_LIMIT) {
                    w2_colour(1);
                    if (NAT_AT(paks, rec->port).rumble_pak == 0 && i == 10)
                        w2_colour(3);
                } else {
                    w2_colour(0x16);
                }
                w2_text(x, y, w2_string(0x26, (u32)(i * 4)));
                if (i == 10) {
                    f32 d2 = (25.0f * scale) * 300.0f;
                    s32 sel;
                    u32 s;

                    w2_project(player, NAT_AT(results_rows, player * 17 + 12).pos, out);
                    x = pp_f2i_s32((f32)out[0] - d2 / board_layout.depth);
                    sel = NAT_AT(paks, rec->port).rumble_pak;
                    y = out[1];
                    if (sel == 0)
                        s = w2_string(0x20, 0);
                    else
                        s = w2_string(0x22, (u32)((s32)(s8)slot->ctrl[10] * 4));
                    w2_text(x, y, s);
                }
            }
        }
    }
end:
    justify_v = 3;
    justify = 0;
    (screen_fade_set)(-1.0f);
    pp_text_depth_set(0.0f);
    nat_local_release(buf);
}

PPRet pp_thunk_game_results_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_results_exit((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_game_results_exit = { "game_results_exit", 0x800FFDE8u, "i", 'v', 32, pp_thunk_game_results_exit, 'o' };
