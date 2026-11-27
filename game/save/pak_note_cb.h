/*
 * pak_note_cb.h -- the callback ids a Controller Pak note record and the pak error box carry.
 *
 * PakNote.func / func_arg are code addresses of the original in the state (they are part of the state image); the ids are named here once, so no
 * function body spells an address. Each id is the code address of the one routine any caller installs (see native/nat_dispatch.h,
 * NAT_PAK_NOTE_TARGETS). The poll argument of the pak error box is a function pointer.
 *
 * ROM: none (C helper)
 */
#ifndef PAK_NOTE_CB_H
#define PAK_NOTE_CB_H
#include "native/types.h"

enum {
    PAK_NOTE_FUNC_GHOST_ENTRIES_DROP = 0x80094C28,    /* PakNote.func of a ghost note: save/ghost_entries_drop.c */
    PAK_NOTE_FUNC_ARG_GHOST_REF_REPLACE = 0x800949D4  /* PakNote.func_arg of a ghost note: save/ghost_ref_replace.c */
};

/* The pak error box (frontend/pak_error_box.c). `poll` is the routine prompt_box_update polls while the box is up, or NULL: the only one any caller
 * passes is pak_is_disabled, which the box calls with no argument (its port argument reads as 0): pak_error_poll_is_disabled. */
typedef s32 (*PakErrorPollFn)(void);
s32 pak_error_poll_is_disabled(void);
void pak_error_box_show(s32 port, s32 mode, s8 *flag_a, s8 *flag_b, PakErrorPollFn poll);

#endif
