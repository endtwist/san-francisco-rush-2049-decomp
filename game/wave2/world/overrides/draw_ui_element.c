/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : draw_ui_element   ROM addr : 0x800C7110   size: 240 bytes
 *   source   : hand-decompiled from the ROM disassembly (batch 15 lane G); the name is
 *              historical: the body VALIDATES a save block (none of the drafts / attempts
 *              is this function's body).
 * IPA (o32-breaking group): the C parameters arrive in t0 (handle), t1 (delete-on-error
 * flag), t2 (check the second section too); a0..a3 are free scratch. The callee
 * 0x800B466C (block checksum, symbol format_string_parse) touches only v0/v1/a0/a1/t6/at,
 * so the ROM keeps a2 (block), a3 (verdict), t0..t2 live across it. Oracle argmap
 * `args=t0,t1,t2`; ROM-callee map 800C7110 t0,t1,t2 (tools/port2/world/data).
 *   block = **(*handle + 0x28): byte +4 must be 0x11 (format), checksum(block + 4, 0x40) must
 *   equal word +0; with t2 also checksum(block + 0x58, word +0x3C) == word +0x44. Any failure
 *   sets the verdict to 1; with t1 set a failure instead deletes the pak file (0x800A2680 on
 *   the object's +4 request node, when present) and returns 0. Returns the verdict. */
#include "pp_rt.h"

static s32 fail_delete(u32 handle)
{
    u32 node = pp_ld_u32(pp_ld_u32(handle) + 4);
    if (node != 0)
        pp_call_v(0x800A2680u, "i", "AdjustSpeed", 1, pp_ai(node));
    return 0;
}

s32 pp_draw_ui_element(u32 handle, s32 del, s32 both)
{
    u32 obj = pp_ld_u32(handle);
    u32 block = pp_ld_u32(pp_ld_u32(obj + 0x28));
    s32 bad = 0;
    if (pp_ld_u8(block + 4) != 0x11) {
        bad = 1;
        if (del != 0) {
            u32 node = pp_ld_u32(obj + 4);
            if (node != 0)
                pp_call_v(0x800A2680u, "i", "AdjustSpeed", 1, pp_ai(node));
            return 0;
        }
    }
    if ((u32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai(block + 4), pp_ai(0x40u)) != pp_ld_u32(block)) {
        bad = 1;
        if (del != 0)
            return fail_delete(handle);
    }
    if (both == 0)
        return bad;
    if ((u32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai(block + 0x58), pp_ai(pp_ld_u32(block + 0x3C)))
        == pp_ld_u32(block + 0x44))
        return bad;
    if (del != 0)
        return fail_delete(handle);
    return 1;
}

PPRet pp_thunk_draw_ui_element(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_draw_ui_element(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_draw_ui_element = { "draw_ui_element", 0x800C7110u, "iii", 'i', 32, pp_thunk_draw_ui_element, 'o' };
