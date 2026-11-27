/*
 * dl_view.h -- a model display list as the renderer draws it: a window on the words of the memory view.
 *
 * The bytes the renderer draws for a model's display list are the words of the loaded block in the memory view (res_slot_fixup.c), not the
 * loader's copy that NlModelLevel.dl points into. A DlView is a window of those words (thunk_dl_load: the commands up to the list's end, as a
 * byte command buffer of big-endian words, dl_bytes.h); closing it writes the words the walk changed back to the view. The accessors open the
 * list of a model level, the list at an address a command names (0xDE call / branch, 0xE1 + 0x04, normalized by dl_normalize_addr), and the
 * same list again at a command (after a walk into another list wrote to the view).
 */
#ifndef DL_VIEW_H
#define DL_VIEW_H
#include "native/types.h"
#include "native/nat_gbi.h"
#include "native/loaders/nl_objs.h"
#include "dl_bytes.h"
#include "thunk_words.h"

typedef struct DlView {
    ThunkBytes win;
} DlView;

/* the window starts at address `at`; returns its first command */
static inline u8 *dl_view_open_n64(DlView *v, u32 at)
{
    return thunk_dl_load(&v->win, at, 8192, 0, 2);
}

/* the display list of a model level: the list, or the list the verbatim word of an unused level names; NULL (nothing opened): none */
static inline u8 *dl_view_open_level(DlView *v, const NlModelLevel *level)
{
    u32 at = level->dl != NULL ? gfx_address_of(level->dl) : level->raw_dl;

    return at != 0 ? dl_view_open_n64(v, at) : NULL;
}

/* writes the changed words back to the view */
static inline void dl_view_close(DlView *v)
{
    thunk_bytes_store(&v->win);
}

/* closes the window and opens the list again at command `cmd` of it (the view may have changed under the window); returns that command */
static inline u8 *dl_view_reopen_at(DlView *v, const u8 *cmd)
{
    u32 at = v->win.n64 + (u32)(cmd - v->win.buf);

    dl_view_close(v);
    return dl_view_open_n64(v, at);
}

#endif
