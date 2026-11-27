/*
 * pak_error_box -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The registry form of the error callback: (port, mode, unused, unused, retry flag address, abort flag address, poll); the native function is
 * pak_error_box (game/frontend/pak_error_box.c) over the two flag bytes.
 */
#include "runtime/pp_registry.h"
#include "native/nat_thunk.h"

void pak_error_box(u32 port, s32 mode, u32 unused_2, u32 unused_3, u32 retry_addr, u32 abort_addr, u32 poll);

static PPRet dc_thunk_pak_error_box(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    pak_error_box(a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo dc_info_pak_error_box = { "pak_error_box", 0x800DE20Cu, "iiiiiii", 'v', 32, dc_thunk_pak_error_box, 'g' };
