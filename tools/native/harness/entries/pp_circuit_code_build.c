/*
 * pp_circuit_code_build -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_bounds.h"
#include "native/profile_types.h"
#include "../tools/native/harness/nat_thunk.h"
#include "native/nat_profile_view.h"
#include "rom_calls.h"
#include "modes/modes.h"

void pp_circuit_code_build(u8 *out, const ProfileOwner *owner);

static PPRet dc_thunk_pp_circuit_code_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_code_build((u8 *)nat_ptr(a[0].v.i), profile_owner_of(NAT_AT(players, current_player).profile));
    return r;
}
const PPPortInfo dc_info_pp_circuit_code_build = { "circuit_code_build", 0x800F42C8u, "i", 'v', 32, dc_thunk_pp_circuit_code_build, 'g' };