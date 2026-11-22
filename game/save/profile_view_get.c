/*
 * profile_view_get — returns the camera view of the current mode block.
 *
 * Takes a profile handle. The mode byte at +71 picks the block: the view byte is
 * +99 for mode 6, +115 for mode 4, +135 for mode 5 and +79 for any other mode.
 *
 * Native: the handle is a ProfileRef (profile slot -> data cell -> the note block); the view byte is the fourth byte of the mode group.
 *
 * ROM: 0x800CDE38 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

u8 pp_profile_view_get(const ProfileRef *handle);

u8 pp_profile_view_get(const ProfileRef *handle)
{
    const ProfileBlock *p = handle->slot->next->data;

    switch (p->mode) {
    case 6:
        return p->b6[3];
    case 4:
        return p->b4[3];
    case 5:
        return p->b5[3];
    default:
        return p->a[3];
    }
}
