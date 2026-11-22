/*
 * results_screen_mode_set — switches the post-race screen to a new mode.
 *
 * Does nothing when mode equals the current mode (0x80140B20). Otherwise it removes the looping blit (0x801148CC), tears down the old mode (modes 1 and 3 clear each player's sound handles at 0x80149418), stores the
 * new mode and sets it up: 0 frees the results boxes, 1 and 3 create the per-player boxes, 2 and 4 build their panels (4 also runs ghost_record_match for each ghost), 5 prints the standings text
 * (results_standings_text); it ends by creating a multi-blit from the table at 0x801148A8 and keeping its handle.
 *
 * ROM: 0x800F1210 (1816 bytes)
 *
 * Native: the current mode is cur_80140B20, the box handles are the `handle` members of results_boxes[4] (one per human player),
 * results_80146208 (mode 2), results_menu_boxes[3] (mode 4: title and two panels) and results_title_boxes[2] (mode 5), the
 * per-player rectangles are results_player_boxes[(nplayers - 1) * 4 + player] (ResultsBox: x, y, w, h), the mode-5 table selector is
 * results.record_kind, the title string comes out of lang_text as in results_standings_text, the ghost save row is ghost_save_row and the
 * ghost's port byte ghost.save_port. A box handle is the box record ui_box_create answers (a pointer into the UI box table); the looping blit is a
 * Blit chain made from the descriptor results_blit. The text, blit and box calls are direct; the tick and the text lock stay registry calls. A player index
 * or player count outside the tables is a fault (the original read and wrote the neighbouring words).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_str.h"
#include "rom_calls.h"
#undef ui_box_release
#undef RemoveBlit
void pp_ui_box_release(arr_80116DE4_t *box);
void RemoveBlit(Blit *blit);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);
s32 pp_text_width(const u8 *str, s16 maxlen);
s16 pp_text_line_height(void);
void pp_results_standings_text(void);
void pp_results_boxes_free(void);
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
s32 pp_text_font_set(s32 selection);
void pp_ghost_record_match(s32 idx);

/* the box rectangles table has four player counts of four rectangles */
#define RESULTS_BOX_ROWS 16

/* a registered box handle: released and cleared when set */
static void box_clear(arr_80116DE4_t **handle)
{
    if (*handle != NULL) {
        pp_ui_box_release(*handle);
        *handle = NULL;
    }
}

static arr_80116DE4_t *box_create(s32 x, s32 y, s32 right, s32 bottom, u32 colour)
{
    return pp_ui_box_create(x, y, right, bottom, colour, 0, 0, 0);
}

/* the text under the font of the given size, taken under the text lock */
static void font_locked(s32 font)
{
    rom_osRecvMesg(0x801461D0u, 0, 1);
    pp_text_font_set(font);
    rom_osSendMesg(0x801461D0u, 0, 0);
}

/* a box for the player rectangles of the current player count (0xB0 is the panel colour) */
static void player_boxes_make(void)
{
    s32 i;

    for (i = 0; i < num_humans; i++) {
        arr_80116DE4_t **handle = &results_boxes[nat_idx(i, 4)].handle;
        const ResultsBox *rect;

        if (*handle != NULL)
            continue;
        rect = &results_player_boxes[nat_idx((nplayers - 1) * 4 + i, RESULTS_BOX_ROWS)];
        *handle = box_create(rect->x, rect->y, rect->w + rect->x, rect->h + rect->y, 0xB0u);
    }
    viScheduleTick(600.0f);
}

/* the title box: centred on the width of the string `obj` */
static arr_80116DE4_t *title_box_make(const u8 *obj)
{
    s32 width = pp_text_width(obj, -1);
    s32 line = pp_text_line_height();
    s32 half = width / 2;

    return box_create(0x98 - half, 6, half + 0xA8, line + 0xE, 0xB0u);
}

void pp_results_screen_mode_set(s32 mode);

void pp_results_screen_mode_set(s32 mode)
{
    s32 cur = cur_80140B20;
    s32 shown;
    s32 i;

    if (mode == cur)
        return;
    if (snd_1148CC != NULL) {
        RemoveBlit(snd_1148CC);
        snd_1148CC = NULL;
        cur = cur_80140B20;
    }
    switch (cur) {                                   /* tear down the old mode */
    case 1:
    case 3:
        for (i = 0; i < num_humans; i++)
            box_clear(&results_boxes[nat_idx(i, 4)].handle);
        break;
    case 2:
        box_clear(&results_80146208.sound_handles);
        break;
    case 4:
        for (i = 0; i < 3; i++)
            box_clear(&results_menu_boxes[i].handle);
        break;
    case 5:
        for (i = 0; i < 2; i++)
            box_clear(&results_title_boxes[i].handle);
        break;
    }
    cur_80140B20 = mode;
    shown = mode;
    switch (mode) {                                  /* set up the new mode */
    case 0:
        pp_results_boxes_free();
        shown = cur_80140B20;
        break;
    case 1:
    case 3:
        player_boxes_make();
        shown = cur_80140B20;
        break;
    case 2:
        results_80146208.sound_handles = box_create(0x53, 0x46, 0xED, 0x88, 0xC0u);
        viScheduleTick(600.0f);
        shown = cur_80140B20;
        break;
    case 4:
        if (results_menu_boxes[0].handle == NULL) {
            font_locked(0xD);
            results_menu_boxes[0].handle = title_box_make(results_title_text);
        }
        if (results_menu_boxes[1].handle == NULL) {
            s32 line;

            font_locked(0xA);
            line = pp_text_line_height();
            results_menu_boxes[1].handle = box_create(0x5B, 0x33, 0xE5, line * 3 + 0x3B, 0xB0u);
        }
        if (results_menu_boxes[2].handle == NULL) {
            s32 line;

            font_locked(0xA);
            line = pp_text_line_height();
            results_menu_boxes[2].handle = box_create(0x5B, 0x6A, 0xE5, line * 5 + 0x72, 0xB0u);
        }
        viScheduleTick(600.0f);
        ghost_save_row = 0;
        ghost.save_port = 0;
        for (i = 0; i != 4; i++)
            pp_ghost_record_match(i);
        shown = cur_80140B20;
        break;
    case 5:
        results.record_kind = game_mode == 2 ? 2 : 0;
        pp_results_standings_text();
        if (results_title_boxes[0].handle == NULL) {
            const u8 *obj;

            font_locked(0xD);
            obj = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x36) * 4u + (u32)(results.record_kind * 4));
            results_title_boxes[0].handle = title_box_make(obj);
        }
        if (results_title_boxes[1].handle == NULL)
            results_title_boxes[1].handle = box_create(8, 0x4B, 0x138, 0xC8, 0xB0u);
        viScheduleTick(game_mode == 2 ? 30.0f : 15.0f);
        shown = cur_80140B20;
        break;
    }
    if (shown != 0)
        snd_1148CC = pp_NewMultiBlit(0, 0, &results_blit, 1);
}

PPRet pp_thunk_results_screen_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_results_screen_mode_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_screen_mode_set = { "results_screen_mode_set", 0x800F1210u, "i", 'v', 32, pp_thunk_results_screen_mode_set, 'o' };
