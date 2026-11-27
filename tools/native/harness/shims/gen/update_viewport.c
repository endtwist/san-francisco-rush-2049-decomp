/*
 * update_viewport — registry entry of update_viewport (the typed function is boot/boot_vi.c).
 *
 * ROM: 0x80001F2C  update_viewport
 * Native: moves the VI viewport by an offset and rebuilds the VI mode; the definition under the ROM name is update_viewport of boot/boot_vi.c.
 * pp_update_viewport is the name the callers of other files still use; it is the same function.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "boot/boot_vi.h"

void pp_update_viewport(s32 x, s32 y);

void pp_update_viewport(s32 x, s32 y)
{
    update_viewport(x, y);
}

PPRet pp_thunk_update_viewport(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    update_viewport((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_update_viewport = { "update_viewport", 0x80001F2Cu, "ii", 'v', 32, pp_thunk_update_viewport, 'g' };
