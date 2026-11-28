/*
 * ghost_save_update — per-frame input handling of the ghost save menu.
 *
 * Keeps a selected ghost slot (ghost.save_port, 0..3, wrapping) and a selected row (ghost_save_row, 0..3, wrapping). Row 1 is
 * skipped, and so is row 2 when the slot's status is neither 0 nor 1. With the pad bits of any_cur / any_edge: 0x1000 / 0x2000
 * move the slot back / forward on row 0, 0x0400 / 0x0800 move the row, and 0x0003 acts on the current row. Row 2 calls
 * pak_ghost_save for an empty slot, opens the confirm dialog (yes/no) for a used one, or opens the notice for a mismatched name;
 * row 3 discards the ghost and switches the results screen to mode 5, as does closing the saved notice. Every frame ends with
 * ghost_record_match for the selected slot.
 *
 * ROM: 0x800F1930 (980 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
void pp_results_screen_mode_set(s32 mode);
void pp_ghost_record_match(s32 idx);

void pp_ghost_save_update(void);
s32 pak_ghost_save(s32 port, ProfileRef *profile, PakEntrySlot *slot, s32 discard);

/* saves the ghost to the selected slot */
static s32 save_selected(s32 discard)
{
    return pak_ghost_save((s32)ghost.save_port, players[0].profile, ghost.compressed, discard);
}

/* rows 1, and 2 on a slot that is neither empty nor used, are not selectable */
static int row_skipped(void)
{
    return ghost_save_row == 1 || (ghost_save_row == 2 && ARRAY_AT(ghost_port_status, ghost.save_port) != 0 && ARRAY_AT(ghost_port_status, ghost.save_port) != 1);
}

void pp_ghost_save_update(void)
{
    s32 finished;

    while (row_skipped()) {
        ghost_save_row = ghost_save_row - 1;
        if (ghost_save_row < 0)
            ghost_save_row = 3;
    }
    if (ghost_save.confirm_open == 1 && (any_cur & 12288)) {
        if (any_edge & 12288)
            ghost_save.confirm_yes = (s8)!ghost_save.confirm_yes;
    } else if (ghost_save_row == 0 && (any_cur & 12288)) {
        if (any_edge & 4096) {
            ghost.save_port = (s8)(ghost.save_port - 1);
            if (ghost.save_port < 0)
                ghost.save_port = 3;
        } else if (any_edge & 8192) {
            ghost.save_port = (s8)(ghost.save_port + 1);
            if (ghost.save_port > 3)
                ghost.save_port = 0;
        }
    } else if (any_edge & 3072) {
        if (any_edge & 1024) {
            do {
                ghost_save_row = ghost_save_row - 1;
                if (ghost_save_row < 0)
                    ghost_save_row = 3;
            } while (row_skipped());
        } else if (any_edge & 2048) {
            do {
                ghost_save_row = ghost_save_row + 1;
                if (ghost_save_row > 3)
                    ghost_save_row = 0;
            } while (row_skipped());
        }
    } else if (any_edge & 3) {
        finished = 0;
        if (ghost_save.notice_name_open == 1) {
            ghost_save.notice_name_open = 0;
        } else if (ghost_save.confirm_open == 1) {
            if ((any_edge & 2) && ghost_save.confirm_yes == 1) {
                if (save_selected(0))
                    ghost_save.notice_port_open = 1;
            }
            ghost_save.confirm_open = 0;
        } else if (ghost_save.notice_port_open == 1) {
            ghost_save.notice_port_open = 0;
            finished = 1;
        } else if ((any_edge & 2) && ghost_save_row == 2) {
            s32 status = ARRAY_AT(ghost_port_status, ghost.save_port);

            if (status == 0) {
                if (save_selected(0))
                    ghost_save.notice_port_open = 1;
            } else if (status == 1) {
                ghost_save.confirm_open = 1;
                ghost_save.confirm_yes = 0;
                ghost_save.notice_port_open = 0;
            } else if (status == 2) {
                ghost_save.notice_name_open = 1;
            }
        }
        if (ghost_save_row == 3) {
            save_selected(1);
            ghost.compressed = NULL;
            finished = 1;
        }
        if (finished == 1)
            pp_results_screen_mode_set(5);
    }
    pp_ghost_record_match((s32)ghost.save_port);
}
