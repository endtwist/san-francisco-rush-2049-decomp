/*
 * profile_track_get -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the profile chain (ProfileOwner) that the original read from the state through the profile handle it was given: the entry
 * builds the chain from the handle by reading the image (dc_profile_view.h) and passes it with the mode.
 */
#include "../tools/native/harness/nat_thunk.h"
#include "dc_profile_view.h"

u8 profile_track_get(const ProfileOwner *a0, s32 mode);

static PPRet dc_thunk_profile_track_get(const PPArg *a)
{
    PPRet r;
    DcProfileView *view = dc_profile_view(a[0].v.i);

    memset(&r, 0, sizeof r);
    r.i = (u32)profile_track_get(&view->owner, (s32)a[1].v.i);
    free(view);
    return r;
}
const PPPortInfo dc_info_profile_track_get = { "profile_track_get", 0x800CDC3Cu, "ii", 'i', 8, dc_thunk_profile_track_get, 'g' };
