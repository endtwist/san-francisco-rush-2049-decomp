/*
 * ghost_save_update — per-frame input handling of the ghost save menu.
 *
 * Keeps a selected ghost slot (0x801460C0, 0..3, wrapping) and a selected
 * row (0x80144DA0, 0..3, wrapping). Rows 1, and 2 when the slot's status
 * word (0x801461C0[slot]) is neither 0 nor 1, are skipped. Using the pad
 * words at 0x80156944 and 0x8015694C: bits 0x1000 / 0x2000 move the slot
 * back / forward on row 0, bits 0x0400 / 0x0800 move the row, and bits
 * 0x0003 act on the current row: row 2 calls pak_ghost_save for an empty
 * slot, starts a confirm state (0x801460FC, with a yes/no byte at
 * 0x80146131) for a used one, or raises 0x801460F0; row 3 finishes the
 * save and switches the results screen to mode 5. Ends every frame by
 * calling ghost_record_match for the selected slot.
 *
 * Native: the slot is ghost.save_port, the row ghost_save_row, the slot statuses arr_801461C0[] (ghost_record_match writes them), the pad words any_cur / any_edge
 * and the screen's flags the members of ghost_save (notice_name_open, confirm_open, confirm_yes, notice_port_open = the saved flag). The ghost is ghost.compressed (a
 * PakEntrySlot), the profile players[0].handle_48. pak_ghost_save (converted: game/save/pak_ghost_save.c) is a direct call in the end state; ghost_record_match and
 * results_screen_mode_set are registry calls. A slot outside the ten status words is a fault.
 *
 * ROM: 0x800F1930 (980 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
void pp_ghost_record_match(s32 idx);

void pp_ghost_save_update(void);
s32 (pak_ghost_save)(s32 port, default_car_t *profile, PakEntrySlot *slot, s32 discard);   /* the native function; the name in parentheses bypasses the registry macro of rom_calls.h */

/* the save of the selected slot: the registry call in the harness, the direct call in the end state */
static s32 save_selected(s32 discard)
{
    s32 result = 0;

    NAT_CALL(result = pak_ghost_save((s32)ghost.save_port, nat_map_n64(players[0].handle_48), nat_map_n64(ghost.compressed), discard),
             result = (pak_ghost_save)((s32)ghost.save_port, players[0].handle_48, ghost.compressed, discard));
    return result;
}

/* rows 1, and 2 on a slot that is neither empty nor used, are not selectable */
static int row_skipped(void)
{
    return ghost_save_row == 1 || (ghost_save_row == 2 && NAT_AT(arr_801461C0, ghost.save_port) != 0 && NAT_AT(arr_801461C0, ghost.save_port) != 1);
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
            s32 status = NAT_AT(arr_801461C0, ghost.save_port);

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
            results_screen_mode_set(5);
    }
    pp_ghost_record_match((s32)ghost.save_port);
}

PPRet pp_thunk_ghost_save_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_save_update();
    return r;
}
const PPPortInfo pp_info_ghost_save_update = { "ghost_save_update", 0x800F1930u, "", 'v', 32, pp_thunk_ghost_save_update, 'g' };
