/*
 * pak_note_cb.h -- the callbacks a Controller Pak note record and the pak error box carry.
 *
 * PakNote.func and func_arg are function pointers: a ghost note carries ghost_entries_drop (called when the note goes) and ghost_ref_replace, a
 * profile note the same pair, any other note none. The poll argument of the pak error box is a function pointer.
 *
 * ROM: none (C helper)
 */
#ifndef PAK_NOTE_CB_H
#define PAK_NOTE_CB_H
#include "native/types.h"

void pp_ghost_entries_drop(PakNoteHandle *note);                      /* save/ghost_entries_drop.c: PakNote.func */
void pp_ghost_ref_replace(PakNoteHandle *from, PakNoteHandle *to);    /* save/ghost_ref_replace.c: PakNote.func_arg */

/* The pak error box (frontend/pak_error_box.c). `poll` is the routine prompt_box_update polls while the box is up, or NULL: the only one any caller
 * passes is pak_is_disabled, which the box calls with no argument (its port argument reads as 0): pak_error_poll_is_disabled. */
typedef s32 (*PakErrorPollFn)(void);
s32 pak_error_poll_is_disabled(void);
void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, PakErrorPollFn poll);

#endif
