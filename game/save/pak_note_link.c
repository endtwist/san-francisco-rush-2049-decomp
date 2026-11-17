/*
 * pak_note_link — links an opened note handle onto its port's note list.
 *
 * Inserts node (arg1) into the list at 0x80144D60 + port * 16, where the
 * port is byte +16 of the node's object, before the list's current head
 * (+8). arg0 is not used.
 *
 * ROM: 0x800A2D0C (56 bytes)
 */
#include "pp_rt.h"

void pp_pak_note_link(s32 arg0, u32 arg1);

void pp_pak_note_link(s32 arg0, u32 arg1)
{
    {
        u32 temp_a0;
        if (arg0)
            {
            }
        temp_a0 = (u32)(pp_ld_u8((u32)pp_ld_s32(arg1) + 16 * 1u) * 16) * 1u + 0x80144D60u;
        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(temp_a0), pp_ai(arg1), pp_ai(pp_ld_u32(temp_a0 + 8 * 1u)));
    }
}

PPRet pp_thunk_pak_note_link(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_link((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_link = { "pak_note_link", 0x800A2D0Cu, "ii", 'v', 32, pp_thunk_pak_note_link, 'g' };
