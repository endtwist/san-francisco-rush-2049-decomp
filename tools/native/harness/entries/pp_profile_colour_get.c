/*
 * pp_profile_colour_get -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the profile chain (ProfileOwner) that the original read from the state through the profile handle it was given: the entry
 * builds the chain from the handle by reading the image (dc_profile_view.h) and passes it.
 */
#include "../tools/native/harness/nat_thunk.h"
#include "dc_profile_view.h"

u8 pp_profile_colour_get(const ProfileOwner *owner);

static PPRet dc_thunk_pp_profile_colour_get(const PPArg *a)
{
    PPRet r;
    DcProfileView *view = dc_profile_view(a[0].v.i);

    memset(&r, 0, sizeof r);
    r.i = (u32)pp_profile_colour_get(&view->owner);
    free(view);
    return r;
}
const PPPortInfo dc_info_pp_profile_colour_get = { "profile_colour_get", 0x800CDDE8u, "i", 'i', 8, dc_thunk_pp_profile_colour_get, 'g' };
