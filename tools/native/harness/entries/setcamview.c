/*
 * setcamview -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "native/n64_stage.h"
#include "native/array_bounds.h"
#include "native/profile_types.h"
#include "native/profile_view.h"

void setcamview(CarData *e, const ProfileOwner *owner);
void setcamview_for(CarData *e);

static PPRet dc_thunk_setcamview(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    setcamview_for((CarData *)n64_ptr(a[0].v.i));
    return r;
}
const PPPortInfo dc_info_setcamview = { "setcamview", 0x800EB028u, "i", 'v', 32, dc_thunk_setcamview, 'g' };