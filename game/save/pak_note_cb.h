/*
 * pak_note_cb.h -- the callback ids a Controller Pak note record and the pak error box carry.
 *
 * PakNote.func / func_arg and the poll argument of pak_error_box_show are code addresses of the original in the state (they are part of the
 * state image); the ids are named here once, so no function body spells an address. Each id is the code address of the one routine any
 * caller installs (see native/nat_dispatch.h, NAT_PAK_NOTE_TARGETS).
 *
 * ROM: none (C helper)
 */
#ifndef PAK_NOTE_CB_H
#define PAK_NOTE_CB_H

enum {
    PAK_NOTE_FUNC_GHOST_ENTRIES_DROP = 0x80094C28,    /* PakNote.func of a ghost note: save/ghost_entries_drop.c */
    PAK_NOTE_FUNC_ARG_GHOST_REF_REPLACE = 0x800949D4  /* PakNote.func_arg of a ghost note: save/ghost_ref_replace.c */
};

/* the poll argument of pak_error_box_show: save/pak_is_disabled.c */
#define PAK_ERROR_POLL_IS_DISABLED 0x8008A6A4u

#endif
