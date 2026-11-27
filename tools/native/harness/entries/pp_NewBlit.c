/*
 * pp_NewBlit -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The texture name is the address of a string of the ROM data: the entry passes a byte view of that address (nat_bytes_view), which the state export maps
 * back to the address the original stored in the blit; a host copy of the string would be no native object. NewBlit runs InitBlit, so the texture banks
 * its lookup searches are prepared like the ones of InitBlit.
 */
#include "../tools/native/harness/nat_thunk.h"
#include "dc_tex_banks.h"
#include "hud/blit_native.h"

static PPRet dc_thunk_pp_NewBlit(const PPArg *a)
{
    PPRet r;
    u32 name = a[0].v.i;

    memset(&r, 0, sizeof r);
    dc_begin();
    dc_texture_banks_prepare();
    r.i = dc_ret_ptr(pp_NewBlit(name == 0 ? NULL : name == 0xFFFFFFFFu ? (const u8 *)NAT_PTR_NONE : nat_bytes_view(name, 48), (s32)a[1].v.i, (s32)a[2].v.i));
    dc_end();
    return r;
}
const PPPortInfo dc_info_pp_NewBlit = { "NewBlit", 0x800B3704u, "iii", 'i', 32, dc_thunk_pp_NewBlit, 'g' };
