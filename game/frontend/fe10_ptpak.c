/*
 * fe10_ptpak — the Controller Pak manager screen and the main-image pak and ghost functions.
 *
 * The screen (front-end state 0x04000000, entered by holding START at power-on) has pages: 0 the controller list, 1 the note list, 2 the delete confirmation, 3 and 4 message pages (fe_pak_page.page, with the note slots,
 * the selected controller, the free pages, the selected note and the cursors beside it). fe_pak_screen is the per-frame handler (first frame: set up, then
 * page 0; a message box on top takes the input first). fe_pak_set_page, fe_pak_note_find, fe_pak_list_input and fe_pak_ctrl_input switch pages, find a note by index in the controller's note list, and handle the note-list cursor
 * (up, down, scrolling the 8-row window, A or START-and-A opens the delete confirmation) and the controller cursor (A tests the controller and goes to the note list or a message page, B and START leave). fe_pak_draw is the
 * blit callback that draws the title and the current page (fe_pak_draw_ctrls, fe_pak_draw_notes, fe_pak_draw_delete, or a message panel). The file also holds ghost_race_setup (GHOST RACE only: clears the ghost record
 * pointers and records), mines_object_hit and apply_display_mode (main-image functions on the ghost, cheat and reset paths) and the Controller Pak note helpers profile_note_create and pak_note_open.
 *
 * ROM: 0x803990D0 (692 bytes)  fe_pak_screen
 * ROM: 0x80398B40 (160 bytes)  fe_pak_set_page
 * ROM: 0x80398BF0 (68 bytes)  fe_pak_note_find
 * ROM: 0x80398C3C (564 bytes)  fe_pak_list_input
 * ROM: 0x80398E70 (608 bytes)  fe_pak_ctrl_input
 * ROM: 0x803A7918 (576 bytes)  fe_pak_draw
 * ROM: 0x803A7180 (1184 bytes)  fe_pak_draw_notes
 * ROM: 0x803A7620 (760 bytes)  fe_pak_draw_ctrls
 * ROM: 0x803A6F2C (596 bytes)  fe_pak_draw_delete
 * ROM: 0x8039A24C (84 bytes)  fe_pak_box_cb
 * ROM: 0x800D510C (440 bytes)  ghost_race_setup
 * ROM: 0x8010DCFC (660 bytes)  mines_object_hit
 * ROM: 0x80001E58 (44 bytes)  apply_display_mode
 * ROM: 0x800DE20C (584 bytes)  pak_error_box
 * ROM: 0x800CD104 (1088 bytes)  profile_note_create
 * ROM: 0x800A2D4C (1752 bytes)  pak_note_open
 *
 * Native: ordinary C over the native state. The screen's state is fe_pak_overlay / fe_pak_page / fe_pak_list (heap_types.spec), the notes are PakNoteHandle -> PakNote (name, ext_name + 1 the extension
 * string), the controller state paks[port], the language strings entries of the language tables, the text buffers local arrays, and every native callee is called directly. The text formats are C literals, the blit
 * descriptor of the screen a local MultiBlit whose callback word is the registry address of fe_pak_draw. What stays in terms of N64 addresses: the libultra pak calls of pak_note_open
 * (the pfs object is embedded in paks[port]: its address and the file-state slots are given to the calls that still take addresses), the heap image of a note
 * (the handle slot and payload words of the native heap), the file name and extension of the file-state slots (bytes with no native member, read and written in windows), and the ghost save header word
 * (ghost_save_header, the header the results screen reads).
 */
#include "pp_rt.h"
#include <stdio.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "native/nat_profile_blk.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
#undef title_pos_calc        /* rom_calls.h: the registry call macros of the native callees below */
#undef screen_fade_set
#undef RemoveBlit
#undef prompt_box_open
#undef effect_node_alloc
#undef LookInDir
#undef mat3_copy
#undef scene_node_hide
#undef pak_note_flush_locked
#undef pak_error_box
#undef pak_note_delete
#undef heap_free

typedef s32 (*NatPromptPollFn)(void);
typedef struct ListHead { u8 indirect; u8 doubly; u32 count; void *head; void *tail; } ListHead;
/* one descriptor of the table NewMultiBlit reads (36 bytes in the resource) */
typedef struct MultiBlit {
    u32 texname;
    s16 dulx;
    s16 duly;
    s16 width;
    s16 height;
    s16 top;
    s16 bot;
    s16 left;
    s16 right;
    u32 zdepth;
    u32 alpha;
    u32 animfunc;
    u32 animid;
} MultiBlit;

void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);
s16 pp_text_center_x(const u8 *str, s16 x);
s16 pp_text_right_align_x(const u8 *str, s16 x);
s16 pp_text_line_height(void);
s32 pp_text_width(const u8 *str, s16 maxlen);
s32 pp_font_size_set(s32 sel);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
void pp_text_mode_set(u32 first, u32 second);
u8 *pp_text_strcpy(u8 *destination, const u8 *source);
u8 *pp_text_strcat(u8 *destination, const u8 *source);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_menu_input_sound_play(s32 arg0);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_set_next_game_state(s32 arg0);
void pp_view_frame_quads_create(void);
void pp_view_frame_quads_free(void);
void pp_player_state_set(s32 player, s32 value);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const MultiBlit *mblit, s16 nblits);
void RemoveBlit(Blit *blit);
void pp_prompt_box_update(s32 player, s8 *flag_a, s8 *flag_b, s8 *done, NatPromptPollFn poll);
void prompt_box_open(s32 player, s32 mode, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void pak_error_box(u32 box, s32 mode, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6);
s8 pp_pak_enabled_get(s32 port);
u32 pp_pak_free_pages(s32 port);
s32 pp_pak_free_notes_count(s32 i);
s8 pp_pak_present_get(s32 port);
s8 pp_pak_state_byte5_get(s32 port);
s8 pp_pak_state_byte6_get(s32 port);
s32 pp_pak_err_map(s32 error);
void pak_note_delete(PakNoteHandle *node);
void pp_pak_note_link(s32 arg0, PakNoteHandle *arg1);
void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);
s32 pp_pak_port_flush(s32 index, s32 mode);
s32 pak_note_flush_locked(PakNoteHandle *h, s32 mode);
u32 pp_pak_block_checksum(const u8 *data, u32 size);
void pp_pak_str_encode(u8 *output, const u8 *input, u8 limit);
u32 pp_pak_str_decode(u8 *out, const u8 *in, u8 len);
void pp_pak_lock(void);
void pp_profile_init(ProfileRef *h);
void pp_list_insert_before(ListHead *list, void *object, void *before);
void pp_list_remove(ListHead *list, void *object);
void heap_free(u32 address, s32 tag);
u32 pp_heap_handle_alloc(Heap *heap, u32 size);
void pp_ghost_entry_images_release(PakEntrySlot *h);
EffectNode *effect_node_alloc(void);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void mat3_copy(const f32 *src, f32 *dst);
void scene_node_hide(s32 node, s32 mode, u32 views);
void pp_blast_effect_spawn(const void *src, s32 attach, f32 level, s32 cue);
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

void fe_pak_set_page(u32 page);
PakNoteHandle *fe_pak_note_find(s32 index);
void fe_pak_list_input(void);
void fe_pak_ctrl_input(void);
void fe_pak_screen(void);
void fe_pak_draw_notes(void);
void fe_pak_draw_ctrls(void);
void fe_pak_draw_delete(void);
s32 fe_pak_draw(Blit *blit);
s32 fe_pak_box_cb(void);
void ghost_race_setup_port(void);
ProfileRef *ghost_note_create_port(s32 port, const u8 *name);
void mines_object_hit(Target *object);
void apply_display_mode_port(void);
PakNoteHandle *track_process_main_port(s32 port, const u8 *name, const u8 *ext, u32 size, u32 company, u32 game);

extern const PPPortInfo pp_info_pak_is_disabled;       /* game/save/pak_is_disabled.c */
extern const PPPortInfo pp_info_ghost_entries_drop;    /* game/save/ghost_entries_drop.c */
extern const PPPortInfo pp_info_ghost_ref_replace;     /* game/save/ghost_ref_replace.c */
static const PPPortInfo e_draw;

#define PAGE_CONTROLLERS 0
#define PAGE_NOTES 1
#define PAGE_DELETE 2
#define PAGE_NO_PAK 3
#define PAGE_BAD_PAK 4
#define NOTE_ROWS 8                 /* rows of the note list window */
#define NOTE_MAX 0x10               /* notes a pak holds */
#define FILE_SLOTS 16               /* file slots of a pak */
#define FILE_STATE_SIZE 0x28        /* one OSPfsState in the pak record */

/* the string at byte offset off of the language string table */
static const u8 *lang_str(u32 off)
{
    return nat_str_entry(lang_text.strs, off);
}

/* string k of the menu table whose first index is the halfword at byte offset idx of the language header */
static const u8 *menu_str(u32 idx, u32 k)
{
    return nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, idx) * 4u + k * 4u);
}

/* the formatted text: one integer or string argument at most (the formats are C literals) */
static void format_int(u8 *buf, const char *fmt, s32 v)
{
    RdlArg args[2];

    args[0].k = 'i';
    args[0].v.i = v;
    args[1].k = 0;
    pp_text_sprintf(buf, (const u8 *)fmt, args);
}

static void format_str(u8 *buf, const char *fmt, const u8 *s)
{
    RdlArg args[2];

    args[0].k = 'p';
    args[0].v.p = s;
    args[1].k = 0;
    pp_text_sprintf(buf, (const u8 *)fmt, args);
}

/* the sound effect k */
static void sfx(u32 k)
{
    pp_snd_play(k, 0, 1, 0);
}

/* ---- 0x80398B40 --------------------------------------------------------------------------------- */
void fe_pak_set_page(u32 page)
{
    if (page == PAGE_NOTES) {
        fe_pak_page.slots = NOTE_ROWS;
        fe_pak_page.free_pages = (s16)pp_pak_free_pages(fe_pak_page.port);
        fe_pak_page.note_count = NOTE_MAX;
        if (fe_pak_page.slots < fe_pak_page.note_count)
            fe_pak_list.rows = (s16)fe_pak_page.slots;
        else
            fe_pak_list.rows = fe_pak_page.note_count;
    } else if (page == PAGE_DELETE) {
        fe_pak_page.confirm = 0;
    }
    fe_pak_page.page = page;
}

/* ---- 0x80398BF0 --------------------------------------------------------------------------------- */
/* the handle of the note with file index `index` in the selected controller's note list, or NULL */
PakNoteHandle *fe_pak_note_find(s32 index)
{
    PakNoteHandle *h = NAT_AT(pak_note_lists, fe_pak_page.port).head;

    if (h != NULL) {
        PakNote *note = h->note;

        for (;;) {
            if ((u32)index == note->file)
                break;
            h = note->next;
            if (h == NULL)
                break;
            note = h->note;
        }
    }
    return h;
}

/* ---- 0x80398C3C --------------------------------------------------------------------------------- */
void fe_pak_list_input(void)
{
    u32 repeat = any_repeat;
    u32 edge;
    int pick = 0;

    if (repeat & 0x400) {
        s32 count;

        sfx(0x28);
        fe_pak_page.note_cursor = (s16)(fe_pak_page.note_cursor - 1);
        if (fe_pak_page.note_cursor < 0)
            fe_pak_page.note_cursor = (s16)(fe_pak_page.note_count - 1);
        count = fe_pak_page.note_count;
        if (fe_pak_list.rows < count) {
            s32 c = fe_pak_list.cursor;

            if (c != 0) {
                fe_pak_list.cursor = (s16)(c - 1);
            } else {
                fe_pak_list.top = (s16)(fe_pak_list.top - 1);
                if (fe_pak_list.top < 0)
                    fe_pak_list.top = (s16)(count - 1);
            }
        }
    } else if (repeat & 0x800) {
        s32 count, rows;

        sfx(0x27);
        fe_pak_page.note_cursor = (s16)(fe_pak_page.note_cursor + 1);
        count = fe_pak_page.note_count;
        if (!(fe_pak_page.note_cursor < count))
            fe_pak_page.note_cursor = 0;
        rows = fe_pak_list.rows;
        if (rows < count) {
            s32 c = fe_pak_list.cursor;

            if (rows == c + 1) {
                fe_pak_list.top = (s16)(fe_pak_list.top + 1);
                if (!(fe_pak_list.top < count))
                    fe_pak_list.top = 0;
            } else {
                fe_pak_list.cursor = (s16)(c + 1);
            }
        }
    }
    if (any_repeat & 0xC00)
        fe_pak_page.note = fe_pak_note_find(fe_pak_page.note_cursor);
    edge = any_edge;
    if ((edge & 0x100) && (any_cur & 0x80))
        pick = 1;
    else if ((any_cur & 0x100) && (edge & 0x80))
        pick = 1;
    if (pick) {
        sfx(0x2B);
        if (fe_pak_page.note != NULL)
            fe_pak_set_page(PAGE_DELETE);
        return;
    }
    if (edge & 5) {
        sfx(0x26);
        fe_pak_set_page(PAGE_CONTROLLERS);
    }
}

/* ---- 0x80398E70 --------------------------------------------------------------------------------- */
void fe_pak_ctrl_input(void)
{
    u32 edge = any_edge;

    if (edge & 0x400) {
        sfx(0x28);
        fe_pak_page.port = (s16)(fe_pak_page.port - 1);
        if (fe_pak_page.port < 0)
            fe_pak_page.port = 3;
    } else if (edge & 0x800) {
        sfx(0x27);
        fe_pak_page.port = (s16)(fe_pak_page.port + 1);
        if (!(fe_pak_page.port < 4))
            fe_pak_page.port = 0;
    }
    edge = any_edge;
    if (edge & 2) {
        s32 port = fe_pak_page.port;

        sfx(0x25);
        if (NAT_AT(pads, port).connected == 0) {
            prompt_box_open(port, 1, 0xA, 0x32, 0x12C, 0x8C);
            fe_pak_overlay.msgbox = 1;
            return;
        }
        if (pp_pak_enabled_get(port) == 0) {
            prompt_box_open(fe_pak_page.port, 2, 0xA, 0x32, 0x12C, 0x8C);
            fe_pak_overlay.msgbox = 2;
            return;
        }
        if (pp_pak_state_byte5_get(fe_pak_page.port) != 0) {
            fe_pak_set_page(PAGE_BAD_PAK);
            return;
        }
        if (pp_pak_state_byte6_get(fe_pak_page.port) != 0) {
            fe_pak_set_page(PAGE_NO_PAK);
            return;
        }
        fe_pak_page.note_cursor = 0;
        fe_pak_list.cursor = fe_pak_page.note_cursor;
        fe_pak_list.top = fe_pak_list.cursor;
        fe_pak_page.note = fe_pak_note_find(fe_pak_page.note_cursor);
        fe_pak_set_page(PAGE_NOTES);
        return;
    }
    if (!(edge & 5))
        return;
    pp_menu_input_sound_play((s32)edge);
    pp_set_next_game_state(screen.left_once != 0 ? 0x40000000 : 2);
    if (fe_pak_overlay.set_up == 0)
        return;
    fe_pak_overlay.set_up = 0;
    if (fe_pak_overlay.blit != NULL) {
        RemoveBlit(fe_pak_overlay.blit);
        fe_pak_overlay.blit = NULL;
    }
    pp_view_frame_quads_free();
}

/* ---- 0x803990D0 --------------------------------------------------------------------------------- */
void fe_pak_screen(void)
{
    if (fe_pak_overlay.set_up == 0) {
        MultiBlit desc;

        memset(&desc, 0, sizeof desc);
        desc.texname = 0xFFFFFFFFu;
        desc.top = desc.bot = desc.left = desc.right = -1;
        desc.animfunc = e_draw.addr;
        fe_pak_set_page(PAGE_CONTROLLERS);
        if (gstate & 0x7C03FFFEu)
            pp_view_frame_quads_create();
        fe_pak_overlay.blit = pp_NewMultiBlit(0, 0, &desc, 1);
        pp_player_state_set(-1, 1);
        fe_pak_overlay.set_up = 1;
    }
    if (fe_pak_overlay.msgbox != 0) {
        s8 flag_a = 0, flag_b = 0, done = 0;

        pp_prompt_box_update(fe_pak_page.port, &flag_a, &flag_b, &done, fe_pak_box_cb);
        if (done != 0)
            fe_pak_overlay.msgbox = 0;
        fe_pak_overlay.draw_on = 0;
        return;
    }
    fe_pak_overlay.draw_on = 1;
    {
        u32 port = 0;

        for (;;) {
            s8 present = pp_pak_present_get((s32)port);

            port++;
            if (present != 0) {
                fe_pak_set_page(PAGE_CONTROLLERS);
                break;
            }
            if (port == 4)
                break;
        }
    }
    if (fe_pak_page.page >= 5)
        return;
    switch (fe_pak_page.page) {
    case PAGE_CONTROLLERS: fe_pak_ctrl_input(); return;
    case PAGE_NOTES: fe_pak_list_input(); return;
    case PAGE_DELETE: {
        u32 e = any_edge;

        if (e & 0x3000) {
            pp_menu_input_sound_leftright((s32)e);
            fe_pak_page.confirm = (s8)((u32)(s32)fe_pak_page.confirm < 1u);
            e = any_edge;
        }
        if (e & 2) {
            sfx(0x25);
            if (fe_pak_page.confirm != 0) {
                pak_note_delete(fe_pak_page.note);
                fe_pak_page.free_pages = (s16)pp_pak_free_pages(fe_pak_page.port);
                fe_pak_page.note = fe_pak_note_find(fe_pak_page.note_cursor);
            }
            fe_pak_set_page(PAGE_NOTES);
            return;
        }
        if (e & 5) {
            pp_menu_input_sound_play((s32)e);
            fe_pak_set_page(PAGE_NOTES);
        }
        return;
    }
    default: {   /* the two message pages */
        u32 e = any_edge;

        if (e & 7) {
            pp_menu_input_sound_play((s32)e);
            fe_pak_set_page(PAGE_CONTROLLERS);
        }
        return;
    }
    }
}

/* the string s centred on x range w, drawn at row y */
static void cprint(const u8 *s, s16 w, s32 y)
{
    pp_text_draw(pp_text_center_x(s, w), (s16)y, s);
}

/* ---- 0x803A7180 --------------------------------------------------------------------------------- */
void fe_pak_draw_notes(void)
{
    u8 text[128];
    u8 ext[16];
    s32 y_note = 0x2D;
    s32 y_row;
    s32 row;

    pp_font_size_set(0xB);
    pp_text_color_set(1);
    if (fe_pak_page.note != NULL) {
        pp_text_strcpy(text, menu_str(0x5E, 0));
        if (nat_be32(lang_text.strings, (u32)nat_be16(lang_text.header, 0x5E) * 4u + 4u) != 0) {
            pp_text_strcat(text, (const u8 *)" ");
            pp_text_strcat(text, menu_str(0x5E, 1));
        }
        cprint(text, 0xA0, 0x2D);
        y_note = 0x37;
    }
    pp_text_draw(0x23, 0x41, lang_str(0x150));
    pp_text_draw(pp_text_center_x(lang_str(0x15C), 0xFF), 0x41, lang_str(0x15C));
    y_row = 0x50;
    pp_font_size_set(0xE);
    row = 0;
    if (fe_pak_list.rows > 0) {
        do {
            s32 index = fe_pak_list.top + row;
            PakNoteHandle *h;
            s32 y;

            if (!(index < fe_pak_page.note_count))
                index -= fe_pak_page.note_count;
            h = fe_pak_note_find(index);
            pp_text_color_set(index == fe_pak_page.note_cursor ? 0x16 : 1);
            format_int(text, "%d", index + 1);
            y = (s16)y_row;
            pp_text_draw(pp_text_center_x(text, 0x17), (s16)y, text);
            if (h != NULL) {
                PakNote *note = h->note;

                pp_text_strcpy(text, note->name);
                pp_text_strcpy(ext, note->ext_name + 1);
                if (ext[0] != 0) {
                    pp_text_strcat(text, (const u8 *)".");
                    pp_text_strcat(text, ext);
                }
            } else {
                pp_text_strcpy(text, lang_str(0x254));
            }
            pp_text_draw(0x23, (s16)y, text);
            format_int(ext, "%d", h != NULL ? (s32)h->note->pages : 0);
            pp_text_draw(pp_text_center_x(ext, 0xFF), (s16)y, ext);
            if (index == fe_pak_page.note_cursor && h != NULL) {
                pp_text_color_set(1);
                cprint(text, 0xA0, y_note);
                y_note += 0xA;
            }
            row++;
            y_row += 0xC;
        } while (row < fe_pak_list.rows);
    }
    pp_font_size_set(0xB);
    pp_text_color_set(1);
    if (fe_pak_page.note != NULL) {
        const u8 *hint = lang_str(0x14C);

        if (nat_be32(lang_text.strs, 0x14C) != 0)
            pp_text_draw(pp_text_center_x(hint, 0xA0), (s16)y_note, hint);
    }
    format_int(text, "%d", fe_pak_page.free_pages);
    pp_text_strcat(text, fe_pak_page.free_pages == 1 ? lang_str(0x154) : lang_str(0x158));
    pp_text_strcat(text, fe_pak_page.free_pages == 1 ? lang_str(0x16C) : lang_str(0x170));
    cprint(text, 0xA0, 0xB6);
    {
        RdlArg args[6];

        args[0].k = 'p'; args[0].v.p = lang_str(0x160);
        args[1].k = 'p'; args[1].v.p = lang_str(0x168);
        args[2].k = 'i'; args[2].v.i = ghost_entry_pages;
        args[3].k = 'p'; args[3].v.p = lang_str(0x158);
        args[4].k = 'p'; args[4].v.p = lang_str(0x26C);
        args[5].k = 0;
        pp_text_sprintf(text, (const u8 *)"1%s %s %d%s%s", args);
    }
    cprint(text, 0xA0, 0xC0);
}

/* the first link of a ghost list (the entry's id at +8 in the first list, +4 in the second: a note handle word) whose note is in controller `port`, or NULL */
static int note_in_port(s32 id, s32 port)
{
    PakNoteHandle *h;

    if (id == 0)
        return 0;
    h = (PakNoteHandle *)nat_map_host((u32)id);
    return (u32)port == h->note->port;
}

static int ghost_ref_a_in_port(GhostRefA *link, s32 port)
{
    for (; link != NULL; link = link->next->next) {
        if (note_in_port(link->next->id, port))
            return 1;
    }
    return 0;
}

static int ghost_ref_b_in_port(GhostRefB *link, s32 port)
{
    for (; link != NULL; link = link->next->next) {
        if (note_in_port(link->next->id, port))
            return 1;
    }
    return 0;
}

/* ---- 0x803A7620 --------------------------------------------------------------------------------- */
void fe_pak_draw_ctrls(void)
{
    u8 title[128];
    u8 status[128];
    s32 y = 0x40;
    s32 port;

    for (port = 0; port != 4; port++) {
        s32 selected = port == fe_pak_page.port;
        u32 off;

        pp_font_size_set(selected ? 0xA : 0xB);
        pp_text_color_set(selected ? 0x16 : 1);
        {
            RdlArg args[3];

            args[0].k = 'p'; args[0].v.p = lang_str(0x1EC);
            args[1].k = 'i'; args[1].v.i = port + 1;
            args[2].k = 0;
            pp_text_sprintf(title, (const u8 *)"%s %d", args);
        }
        pp_text_draw(pp_text_center_x(title, 0xA0), (s16)(y - selected), title);
        if (pads[port].connected == 0) {
            off = 0x294;
        } else if (pp_pak_enabled_get(port) == 0) {
            off = 0x2A0;
        } else if (pp_pak_state_byte5_get(port) != 0) {
            off = 0x298;
        } else if (pp_pak_state_byte6_get(port) != 0) {
            off = 0x2A4;
        } else {
            int in_a = ghost_ref_a_in_port(ghost_refs_a.first, port);
            int in_b = ghost_ref_b_in_port(ghost_refs_b.first, port);

            if (in_a || in_b)
                off = 0x27C;
            else if (pp_pak_free_notes_count(port) != 0 && !(pp_pak_free_pages(port) < (u32)ghost_entry_pages))
                off = 0x278;
            else
                off = 0x284;
        }
        format_str(status, "(%s)", lang_str(off));
        pp_text_draw(pp_text_center_x(status, 0xA0), (s16)(y - selected + 0xC), status);
        y += 0x24;
    }
}

/* the message panel of pages 3 / 4: the string at language offset first, the joiner, the string at +0x198 */
static void msg_panel(u8 *buf, u32 first, const char *joiner)
{
    pp_font_size_set(0xB);
    pp_text_color_set(1);
    pp_text_strcpy(buf, lang_str(first));
    pp_text_strcat(buf, (const u8 *)joiner);
    pp_text_strcat(buf, lang_str(0x198));
    pp_text_mode_set(1, 1);
    pp_text_draw_wrapped(0xA0, 0x82, 0x12C, 0xA0, -1, 0, buf);
    pp_text_mode_set(0, 3);
}

/* ---- 0x803A7918 --------------------------------------------------------------------------------- */
s32 fe_pak_draw(Blit *blit)
{
    (void)blit;
    pp_text_depth_set(0.0f);
    pp_font_size_set(0xD);
    pp_text_color_set(0xC);
    pp_text_draw(pp_text_center_x(lang_str(0x274), 0xA0), 0xA, lang_str(0x274));
    if (fe_pak_overlay.draw_on != 0) {
        u8 buf[512];

        if (fe_pak_page.page < 5) {
            switch (fe_pak_page.page) {
            case PAGE_CONTROLLERS: fe_pak_draw_ctrls(); break;
            case PAGE_NOTES: fe_pak_draw_notes(); break;
            case PAGE_DELETE: fe_pak_draw_delete(); break;
            case PAGE_NO_PAK: msg_panel(buf, 0x1A8, "\n\n"); break;
            default: msg_panel(buf, 0x29C, "\n\n"); break;
            }
        }
    }
    pp_text_depth_set(-1.0f);
    return 1;
}

/* ---- 0x800D510C --------------------------------------------------------------------------------- */
void ghost_race_setup_port(void)
{
    s32 k;

    ghost_save_header = NULL;
    if (game_mode != 2)
        return;
    disable_flag = 1;
    for (k = 0; k < num_humans; k++) {
        PakEntrySlot *slot = ghost_binds[k].slot;
        GhostHeader *header;
        CarData *player = &game_car[k];

        if (slot == NULL)
            continue;
        ghost_binds[k].slot = NULL;
        cars[k].selected = 0;
        header = slot->entry->image->header;
        if (header->loaded < 0) {
            header->loaded = 0;
            if (player->place_locked_EF != 0) {
                header->score = player->fintime;
                header->tail = header->head;
                ghost_save_header = header;
            } else {
                u32 lock = nat_map_n64(&unk_80152750.unk_1C[1]);
                u32 buffer = nat_map_n64(header->offset);

                rom_osRecvMesg(lock, 0, 1);
                /* heap free (buffer, tag): C args map to ROM a1, a2 (game/tests/oracle/test/ipa_maps.txt); passing (0, buffer) freed address 0 in production (a ghost race fault at 0x1C) */
                heap_free(buffer, 0);
                rom_osSendMesg(lock, 0, 0);
                header->offset = NULL;
            }
        } else if (header->loaded > 0) {
            pp_ghost_entry_images_release(slot);
        }
    }
    num_humans = 1;
    disable_flag = 0;
}

/* ---- 0x800CD104 ghost note create  ----------------------------------------------
 * (port, name) -> the profile slot reference of the new note, or NULL. Builds the note name (the 9-byte prefix "RUSH2049"; up to 6 name characters, A-Z 0-9 . : ! @ * - = '
 * and space kept, any other byte -> '*'); from the second try on, the try number is printed with "%0*d" (width 5) and its digits written over the name tail (leading '0's only over
 * empty name bytes). A note of that name and the extension "P" already in the controller's list -> next try. Then pak_note_open (port, name, "P", 0x810, 0x3544, 'NRUE') opens / creates
 * the note (NULL -> return NULL); the controller / note slot ghost_profile_refs[16 port + file] gets its record ghost_profile_slots[...], which is filled (note, the
 * callbacks into the note object, the file header in the image: frame counter, flags, name copy, checksum), written (pak_note_mark_dirty, pak_note_flush_locked, pak_port_flush) and inserted
 * into the name-sorted list ghost_refs_a before the first entry whose name compares greater. */
ProfileRef *ghost_note_create_port(s32 port, const u8 *name)
{
    u8 nm[17];
    u8 num[8];
    pak_note_lists_t *list = &NAT_AT(pak_note_lists, port);
    s32 tries = 0;
    s32 used;
    PakNoteHandle *handle;
    PakNote *note;
    ProfileRef *ref;
    ProfileSlot *rec;
    ProfileBlock *block;
    u32 image;
    ProfileRef *before;

    for (;;) {
        PakNoteHandle *h;
        const u8 *p = name;
        s32 k;

        used = 0;
        memset(nm, 0, sizeof nm);
        for (k = 0; k < 9; k++)
            nm[k] = "RUSH2049"[k];
        do {
            u32 c = *p;
            int ok;

            if (c == 0)
                break;
            ok = ((s32)c >= 0x41 && (s32)c < 0x5B) || ((s32)c >= 0x30 && (s32)c < 0x3A) || c == 0x2E || c == 0x3A ||
                 c == 0x21 || c == 0x40 || c == 0x2A || c == 0x2D || c == 0x3D || c == 0x27 || c == 0x20;
            nm[used + 8] = (u8)(ok ? c : 0x2A);
            used++;
            p++;
        } while (used < 6);
        if (tries > 0) {
            snprintf((char *)num, sizeof num, "%0*d", 5, (int)tries);
            for (k = 4; k >= 0; k--) {
                s32 n = 4 - k;
                s32 pw = 1;

                while (n != 0) {
                    pw *= 10;
                    n--;
                }
                if (!(tries < pw) || num[k] != 0x30 || nm[k + 9] == 0)
                    nm[k + 9] = num[k];
            }
        }
        h = list->head;
        while (h != NULL) {
            if (strcmp((const char *)h->note->name, (const char *)nm) == 0 && strcmp((const char *)(h->note->ext_name + 1), "P") == 0)
                break;
            h = h->note->next;
        }
        tries++;
        if (h == NULL)
            break;
    }
    handle = track_process_main_port(port, nm, (const u8 *)"P", 0x810, 0x3544, 0x4E525545u);
    if (handle == NULL)
        return NULL;
    note = handle->note;
    ref = &NAT_AT(ghost_profile_refs, note->port * 16 + note->file);
    rec = &NAT_AT(ghost_profile_slots, note->port * 16 + note->file);
    ref->slot = rec;
    image = (u32)note->enabled;
    rec->next = (ProfileData *)nat_obj_at(NAT_SID_ProfileData, image);
    /* the new profile's defaults (profile_init reads the slot through the reference) */
    pp_profile_init(ref);
    rec->note = handle;
    note = rec->note->note;
    note->func = pp_info_ghost_entries_drop.addr;
    note->func_arg = pp_info_ghost_ref_replace.addr;
    block = pb_data(rec);
    pb_put32(pb_at(block, 4, 4), (u32)sched.retrace_count);
    pb_put32(pb_at(block, 8, 4), (nat_map_n64(ref) << 3) | (u32)port);
    strcpy((char *)pb_at(block, 0xD, (u32)strlen((const char *)name) + 1u), (const char *)name);
    pb_put32(pb_at(block, 0, 4), pp_pak_block_checksum(pb_at(block, 4, 0x18), 0x18));
    memcpy(rec->name, pb_at(block, 0xD, 0xD), 0xD);
    rec->w12 = (s32)pb_get32(pb_at(block, 4, 4));
    rec->w16 = (s32)pb_get32(pb_at(block, 8, 4));
    pp_pak_note_mark_dirty(rec->note, nat_map_n64(block), 0x810);
    pak_note_flush_locked(rec->note, 0);
    pp_pak_port_flush(rec->note->note->port, 1);
    /* the list is sorted by name: the new record goes before the first entry whose name compares greater (the links are ProfileRef records, the entries ProfileSlots) */
    before = (ProfileRef *)ghost_refs_a.first;
    while (before != NULL) {
        if (strcmp((const char *)before->slot->name, (const char *)rec->name) > 0)
            break;
        before = before->slot->link;
    }
    pp_list_insert_before((ListHead *)&ghost_refs_a, ref, before);
    return ref;
}

/* ---- 0x8010DCFC --------------------------------------------------------------------------------- */
void mines_object_hit(Target *object)
{
    CarData *player = &NAT_AT(game_car, object->slot);
    ObjectModel *model = &NAT_AT(object_models, object->type);
    EffectNode *effect;
    TargetData *data;
    f32 m[3][3];
    f32 *dir;
    s32 kind;

    if (cheats_8013FECC.car_mines != 0 && model->shape == 0xEC) {
        player->hidden = 1;
        scene_node_hide(object->node, 0, 0xF);
        object->flags = (u8)(object->flags & 0xF9);
        return;
    }
    if (cheats_8013FECC.cone_mines != 0 && model->shape == 0xEC) {
        Car *car = &NAT_AT(cars, object->slot);

        scene_node_hide(object->node, 0, 0xF);
        pp_blast_effect_spawn(object->pos, 0, 0.4f, 1);
        if (car->enabled == 0)
            car->enabled = 1;
        object->flags = (u8)(object->flags & 0xF9);
        return;
    }
    effect = effect_node_alloc();
    if (effect == NULL)
        return;
    effect->count = 0;
    effect->link = object;
    effect->unk_14 = model->animation;
    effect->value = 5.0f;
    data = object->data;
    object->flags = (u8)(object->flags & 0xF9);
    dir = &data->matrix[2];
    dir[0] = player->dir_14[0] * 0.125f;
    dir[1] = player->dir_14[1] * 0.125f;
    dir[2] = player->dir_14[2] * 0.125f;
    LookInDir(dir, m);
    kind = object->base_texture;
    dir[1] = dir[1] + (kind == 0x153 || kind == 0xED ? 1.0f : 2.0f);
    data->matrix[0] = 12.0f;
    data->handle = 0;
    data->matrix[1] = 15.0f;
    mat3_copy(&m[0][0], object->uv);
    effect->next = freelist;
    freelist = effect;
    pp_car_sfx_play_at(NAT_AT(object_models, object->type).trackA, object->slot, object->soundPos, 2);
}

/* ---- 0x80001E58 --------------------------------------------------------------------------------- */
void apply_display_mode_port(void)
{
    osViSetMode(gViewportStruct.unk_0);
}

/* ---- 0x803A6F2C: page 2 of fe_pak_draw, the delete-confirm panel.
 * The selected note: name and extension joined by "." when the extension is not empty, then the question (language +0x234, the name's suffix +0x238) centred over the name;
 * YES / NO are the strings of the menu table at index +0x30 at (right-aligned to 0x91, 0x82 - !confirm) and (0xAF, 0x82 - !!confirm), the chosen one in font 11 / colour 1, the other in font 10 / colour 0x16. */
void fe_pak_draw_delete(void)
{
    u8 name[128];
    u8 ext[16];
    u8 question[140];
    PakNote *note = fe_pak_page.note->note;
    const u8 *yes, *no;
    s32 h, d;

    question[0] = 0;
    pp_text_strcpy(name, note->name);
    pp_text_strcpy(ext, note->ext_name + 1);
    if (ext[0] != 0) {
        pp_text_strcat(name, (const u8 *)".");
        pp_text_strcat(name, ext);
    }
    pp_text_strcpy(question, lang_str(0x234));
    pp_text_strcat(name, lang_str(0x238));
    pp_font_size_set(0xB);
    pp_text_color_set(1);
    h = pp_text_line_height();
    pp_text_mode_set(1, 1);
    pp_text_draw(0xA0, (s16)(0x82 - 3 * h), question);
    pp_font_size_set(0xE);
    pp_text_draw(0xA0, (s16)(0x82 - 2 * h), name);
    pp_text_mode_set(0, 3);
    yes = menu_str(0x30, 1);
    no = menu_str(0x30, 0);
    pp_font_size_set(fe_pak_page.confirm != 0 ? 0xB : 0xA);
    pp_text_color_set(fe_pak_page.confirm != 0 ? 1 : 0x16);
    d = fe_pak_page.confirm != 0 ? 0 : 1;
    pp_text_draw(pp_text_right_align_x(yes, 0x91), (s16)(0x82 - d), yes);
    pp_font_size_set(fe_pak_page.confirm != 0 ? 0xA : 0xB);
    pp_text_color_set(fe_pak_page.confirm != 0 ? 0x16 : 1);
    d = fe_pak_page.confirm != 0 ? 1 : 0;
    pp_text_draw(0xAF, (s16)(0x82 - d), no);
}

/* ---- 0x8039A24C: the message-box callback fe_pak_screen hands to prompt_box_update (its poll argument): 1 when the selected controller has a pak, else, only while the message box
 * is 2, 1 when its pak state byte 5 is set; 0 otherwise. */
s32 fe_pak_box_cb(void)
{
    if (pp_pak_present_get(fe_pak_page.port) != 0)
        return 1;
    if (fe_pak_overlay.msgbox != 2)
        return 0;
    if (pp_pak_state_byte5_get(fe_pak_page.port) == 0)
        return 0;
    return 1;
}

/* ---- 0x800A2D4C pak_note_open = the pak note open / create  ---------------------
 * (port, note name, extension, size in bytes, company, game code) -> the note handle (a node of the free list pak_801460E0) or NULL.
 * Under the pak lock: the name and the extension to pak font codes; osPfsAllocateFile (pfs, company, game, name, ext, size rounded up to 256, &file) until it
 * succeeds: an error e -> status = pak_err_map (e), unlock, the error callback (port, status, pages, 0, &retry, &abort, status == 3 ? 0 : pak_is_disabled) with pak.error_port = port around it (-1
 * after); status neither 3 nor the port's `enabled` set -> return NULL unlocked; else re-lock; status == 8 (note exists) and retry -> find the slot (k < 16)
 * of the same name / ext / game / company: none -> allocate again; found -> unlock, delete its open handle on the controller list, re-lock; then retry unless
 * status == 6 (retry cleared) -> unlock, NULL. Allocated: osPfsFreeBlocks (pfs, free_bytes), osPfsFileState (pfs, file, the slot's file state) until it succeeds with a non-zero size (error -> the callback as above with
 * pak_is_disabled, `enabled` clear -> slot size = 0, return NULL unlocked; retry -> again; else unlock, size = 0, NULL). Opened: the node from the free list, its note: callbacks 0, port / file,
 * length and pages, the slot's bitmap bytes, the heap image (cleared, bitmap set to 0xFF), the slot flags cleared, the name / extension back to ASCII, linked on the controller list
 * (pak_note_link), unlock, return the node. The pfs object is embedded in paks[port] (+0xC) and the file-state slots follow it (slot k at +0x8C + 0x28 k): the libultra calls take
 * their N64 addresses. */
static void pak_unlock(void)
{
    rom_osSendMesg(nat_map_n64(&unk_80149790.unk_40), 0, 0);
}

/* the pak error callback (the one target of pak_80144008.error_callback) around pak.error_port; *retry / *abort are the bytes it fills in */
static void pak_report(s32 port, PakState *r, u32 pages, int disabled_poll, s8 *retry, s8 *abort_flag)
{
    u32 a4 = nat_local_addr(retry, 1);
    u32 a5 = nat_local_addr(abort_flag, 1);

    pak.error_port = (s8)port;
    pak_error_box((u32)port, (s32)r->status, pages, 0, a4, a5, disabled_poll ? pp_info_pak_is_disabled.addr : 0);
    pak.error_port = (s8)0xFF;
    nat_local_release(retry);
    nat_local_release(abort_flag);
}

PakNoteHandle *track_process_main_port(s32 port, const u8 *name, const u8 *ext, u32 size, u32 company, u32 game)
{
    PakState *r = &NAT_AT(paks, port);
    u8 nm[24], ex[8];
    s8 retry = 0, abort_flag = 0;
    u32 pfs = nat_map_n64(r) + 0xC;
    u32 state_base = nat_map_n64(r) + 0x8C;
    u32 rounded = size + 0xFFu;
    u32 alloc_size = rounded & ~0xFFu;
    u32 file = 0;
    u32 file_addr;
    PakNoteHandle *h;
    PakNote *note;
    u32 sz;

    pp_pak_lock();
    memset(nm, 0, sizeof nm);
    memset(ex, 0, sizeof ex);
    pp_pak_str_encode(nm, name, 0x10);
    pp_pak_str_encode(ex, ext, 4);
    file_addr = nat_local_addr(&file, sizeof file);
    for (;;) {
        u32 nm_addr = nat_local_addr(nm, sizeof nm);
        u32 ex_addr = nat_local_addr(ex, sizeof ex);
        s32 e = osPfsAllocateFile(pfs, company & 0xFFFFu, game, nm_addr, ex_addr, alloc_size, file_addr);

        nat_local_release(nm);
        nat_local_release(ex);
        if (e == 0)
            break;
        r->status = (u32)pp_pak_err_map(e);
        pak_unlock();
        pak_report(port, r, rounded >> 8, r->status != 3, &retry, &abort_flag);
        if (r->status != 3 && r->enabled == 0) {
            nat_local_release(&file);
            return NULL;
        }
        pp_pak_lock();
        if (r->status == 8 && retry != 0) {
            s32 k = 0;
            int found = 0;

            do {
                NatWin wn, we;
                u8 *slot_name = nat_win_open(&wn, state_base + (u32)k * FILE_STATE_SIZE + 0xE, 16);
                u8 *slot_ext = nat_win_open(&we, state_base + (u32)k * FILE_STATE_SIZE + 0xA, 4);
                int same = strcmp((const char *)slot_name, (const char *)nm) == 0 && strcmp((const char *)slot_ext, (const char *)ex) == 0 &&
                           game == (u32)r->file_game[k] && company == r->file_company[k];

                nat_win_close(&wn);
                nat_win_close(&we);
                if (same) {
                    found = 1;
                    break;
                }
                k++;
            } while (k < FILE_SLOTS);
            file = (u32)k;
            if (!found)
                continue;
            pak_unlock();
            for (h = NAT_AT(pak_note_lists, port).head; h != NULL; h = h->note->next) {
                if (file == h->note->file) {
                    pak_note_delete(h);
                    break;
                }
            }
            pp_pak_lock();
        }
        if (r->status == 6 && retry != 0)
            retry = 0;
        if (retry != 0)
            continue;
        pak_unlock();
        nat_local_release(&file);
        return NULL;
    }
    nat_local_release(&file);
    osPfsFreeBlocks(pfs, nat_map_n64(&r->free_bytes));
    for (;;) {
        u32 n = file;
        s32 e = osPfsFileState(pfs, n, state_base + n * FILE_STATE_SIZE);

        if (e == 0 && NAT_AT(r->file_size, n) != 0)
            break;
        r->status = (u32)pp_pak_err_map(e);
        pak_unlock();
        pak_report(port, r, rounded >> 8, 1, &retry, &abort_flag);
        if (r->enabled == 0) {
            NAT_AT(r->file_size, file) = 0;
            return NULL;
        }
        pp_pak_lock();
        if (retry != 0)
            continue;
        pak_unlock();
        NAT_AT(r->file_size, file) = 0;
        return NULL;
    }
    h = pak_801460E0.head;
    pp_list_remove((ListHead *)&pak_801460E0, h);
    note = h->note;
    note->func = 0;
    note->func_arg = 0;
    note->port = (u8)port;
    note->file = (u8)file;
    sz = (u32)NAT_AT(r->file_size, file);
    note->pages = (sz + 0xFFu) >> 8;
    note->length = sz;
    NAT_AT(r->file_bitmap, file) = (u16)((((sz + 0x1Fu) >> 5) + 7u) >> 3);
    {
        u32 image = pp_heap_handle_alloc(NULL, (u32)NAT_AT(r->file_bitmap, file) + note->length);

        note->enabled = (s32)image;
        rom_memset(nat_peek_u32(image), 0, note->length);
        rom_memset(nat_peek_u32((u32)note->enabled) + note->length, 0xFF, NAT_AT(r->file_bitmap, file));
    }
    NAT_AT(r->file_active, file) = 0;
    NAT_AT(r->file_on, file) = 0;
    NAT_AT(r->file_busy, file) = 0;
    {
        NatWin wn, we;
        u8 *slot_name = nat_win_open(&wn, state_base + file * FILE_STATE_SIZE + 0xE, 16);
        u8 *slot_ext = nat_win_open(&we, state_base + file * FILE_STATE_SIZE + 0xA, 4);

        pp_pak_str_decode(note->name, slot_name, 0x10);
        pp_pak_str_decode(note->ext_name + 1, slot_ext, 4);
        nat_win_close(&wn);
        nat_win_close(&we);
    }
    pp_pak_note_link(0, h);
    pak_unlock();
    return h;
}

/* ---- dispatch entries ---------------------------------------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_pak(const PPArg *a) { RET0; (void)a; fe_pak_screen(); return r; }
static PPRet t_page(const PPArg *a) { RET0; fe_pak_set_page(a[0].v.i); return r; }
static PPRet t_find(const PPArg *a) { RET0; r.i = nat_map_n64(fe_pak_note_find((s32)a[0].v.i)); return r; }
static PPRet t_list(const PPArg *a) { RET0; (void)a; fe_pak_list_input(); return r; }
static PPRet t_ctrl(const PPArg *a) { RET0; (void)a; fe_pak_ctrl_input(); return r; }
static PPRet t_draw(const PPArg *a) { RET0; r.i = (u32)fe_pak_draw((Blit *)nat_obj_at(NAT_SID_Blit, a[0].v.i)); return r; }
static PPRet t_notes(const PPArg *a) { RET0; (void)a; fe_pak_draw_notes(); return r; }
static PPRet t_ctrls(const PPArg *a) { RET0; (void)a; fe_pak_draw_ctrls(); return r; }
static PPRet t_ghost(const PPArg *a) { RET0; (void)a; ghost_race_setup_port(); return r; }
static PPRet t_mines(const PPArg *a) { RET0; mines_object_hit((Target *)nat_obj_at(NAT_SID_Target, a[0].v.i)); return r; }
static PPRet t_disp(const PPArg *a) { RET0; (void)a; apply_display_mode_port(); return r; }
static PPRet t_gnc(const PPArg *a) { RET0; r.i = nat_map_n64(ghost_note_create_port((s32)a[0].v.i, nat_bytes_view(a[1].v.i, 32))); return r; }
static PPRet t_boxcb(const PPArg *a) { RET0; (void)a; r.i = (u32)fe_pak_box_cb(); return r; }
static PPRet t_del(const PPArg *a) { RET0; (void)a; fe_pak_draw_delete(); return r; }
static PPRet t_tpm(const PPArg *a)
{
    RET0;
    r.i = nat_map_n64(track_process_main_port((s32)a[0].v.i, nat_bytes_view(a[1].v.i, 32), nat_bytes_view(a[2].v.i, 8), a[3].v.i, a[4].v.i, a[5].v.i));
    return r;
}
static const PPPortInfo e_pak   = { "fe_pak_screen",       0x803990D0u, "",   'v', 32, t_pak,   'A' };
static const PPPortInfo e_page  = { "fe_pak_set_page",     0x80398B40u, "i",  'v', 32, t_page,  'A' };
static const PPPortInfo e_find  = { "fe_pak_note_find",    0x80398BF0u, "i",  'i', 32, t_find,  'A' };
static const PPPortInfo e_list  = { "fe_pak_list_input",   0x80398C3Cu, "",   'v', 32, t_list,  'A' };
static const PPPortInfo e_ctrl  = { "fe_pak_ctrl_input",   0x80398E70u, "",   'v', 32, t_ctrl,  'A' };
static const PPPortInfo e_draw  = { "fe_pak_draw",         0x803A7918u, "i",  'i', 32, t_draw,  'A' };
static const PPPortInfo e_notes = { "fe_pak_draw_notes",   0x803A7180u, "",   'v', 32, t_notes, 'A' };
static const PPPortInfo e_ctrls = { "fe_pak_draw_ctrls",   0x803A7620u, "",   'v', 32, t_ctrls, 'A' };
static const PPPortInfo e_ghost = { "ghost_race_setup",    0x800D510Cu, "",   'v', 32, t_ghost, 'h' };
extern const PPPortInfo pp_info_pak_note_flush_locked;   /* game/save/pak_note_flush_locked.c: native */
static const PPPortInfo e_mines = { "mines_object_hit",    0x8010DCFCu, "i",  'v', 32, t_mines, 'h' };
static const PPPortInfo e_disp  = { "apply_display_mode",  0x80001E58u, "",   'v', 32, t_disp,  'h' };
static const PPPortInfo e_boxcb = { "fe_pak_box_cb",       0x8039A24Cu, "i",  'i', 32, t_boxcb, 'A' };
static const PPPortInfo e_del   = { "fe_pak_draw_delete",  0x803A6F2Cu, "",   'v', 32, t_del,   'A' };
extern const PPPortInfo pp_info_pak_dirty_next;   /* game/save/pak_dirty_next.c: native */
extern const PPPortInfo pp_info_pak_note_flush;   /* game/save/pak_note_flush.c: native */
extern const PPPortInfo pp_info_pak_error_box;   /* game/frontend/pak_error_box.c: native */
static const PPPortInfo e_gnc   = { "profile_note_create",       0x800CD104u, "ii", 'i', 32, t_gnc, 'h' };
extern const PPPortInfo pp_info_pak_ghost_save;   /* game/save/pak_ghost_save.c */
extern const PPPortInfo pp_info_pak_dirty_mark;   /* game/save/pak_dirty_mark.c: native */
extern const PPPortInfo pp_info_pak_note_check_repair;   /* game/save/pak_note_check_repair.c */
static const PPPortInfo e_tpm   = { "pak_note_open",  0x800A2D4Cu, "iiiiii", 'i', 32, t_tpm, 'h' };
const PPPortInfo *const fe10_ptpak_entries[] = { &e_pak, &e_page, &e_find, &e_list, &e_ctrl, &e_draw, &e_notes,
                                                 &e_ctrls, &e_ghost, &pp_info_pak_note_flush_locked, &e_mines, &e_disp, &pp_info_pak_dirty_next, &pp_info_pak_dirty_mark, &pp_info_pak_note_flush, &pp_info_pak_error_box, &e_gnc, &pp_info_pak_ghost_save, &e_boxcb, &e_del, &e_tpm, &pp_info_pak_note_check_repair, NULL };
/* the ports registered in production: ghost_race_setup, the pak manager screen with its page, list, input and draw functions, apply_display_mode,
 * pak_note_flush_locked, mines_object_hit, the dirty-list pair, fe_pak_box_cb, fe_pak_draw_delete, pak_note_open, pak_note_check_repair, pak_note_flush,
 * pak_error_box, profile_note_create and pak_ghost_save */
const PPPortInfo *const fe10_ptpak_validated[] = { &e_ghost, &e_page, &e_find, &e_disp, &pp_info_pak_note_flush_locked, &e_mines, &e_pak, &e_list,
                                                   &e_ctrl, &e_draw, &e_notes, &e_ctrls, &pp_info_pak_dirty_next, &pp_info_pak_dirty_mark, &e_boxcb, &e_del,
                                                   &pp_info_pak_note_flush, &pp_info_pak_error_box, &e_gnc, &pp_info_pak_ghost_save, &e_tpm, &pp_info_pak_note_check_repair, NULL };
