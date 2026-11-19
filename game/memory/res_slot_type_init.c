/*
 * res_slot_type_init — sets a slot's type flag from its resource id.
 *
 * Stores the byte at 0x801234AC + id (the slot's byte +6) into the slot's byte
 * +3. If that value is non-zero and the slot index is not below the byte at
 * 0x80140BDC, the byte is raised to index + 1.
 *
 * ROM: 0x800972C4 (88 bytes)
 * Native: the slot index and the resource id (a byte) are checked against the 64 slots and the 184 entries of the type table arr_801234AC; the byte at 0x80140BDC is lang.unk_0_0.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void pp_res_slot_type_init(s32 arg0);

/* Sets the type flag of slot `arg0` from the type table entry of its resource id; a non-zero flag raises the byte at lang.unk_0_0 to arg0 + 1 unless that is already above arg0. */
void pp_res_slot_type_init(s32 arg0)
{
    arr_80156D38_t *slot = &NAT_AT(arr_80156D38, arg0);
    slot->loaded_3 = NAT_AT(arr_801234AC, slot->type);
    if (slot->loaded_3 != 0) {
        if (!(arg0 < lang.unk_0_0))
            lang.unk_0_0 = (u8)(arg0 + 1);
    }
}

PPRet pp_thunk_res_slot_type_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_slot_type_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_type_init = { "res_slot_type_init", 0x800972C4u, "i", 'v', 32, pp_thunk_res_slot_type_init, 'g' };
