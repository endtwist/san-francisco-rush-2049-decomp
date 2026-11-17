/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : slot_state_lookup   ROM addr 0x800A2504   size 188 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              slot_state_lookup); the attempt candidates call pak_dirty_mark with
 *              stand-in constants (0,0,0,1) and the base.c attempt is an empty stub.
 *   IPA      : the ROM passes its own incoming $a0/$a1/$a2 straight through to
 *              pak_dirty_mark (block-bitmap mark: handle, address, size) and sets
 *              $t3 = 1 (mark); so the C signature is (handle, addr, size) and the
 *              callee map `800A1DD4 a0,a1,a2,t3` is in test/ipa_maps.txt
 *              (tools/port2/loop/argmaps.txt `ipa` line).
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

void pp_pak_note_mark_dirty(u32 h, u32 addr, u32 size);

/* slot_state_lookup @ 0x800A2504: hand decompiled (wave2/loop) */
void pp_pak_note_mark_dirty(u32 h, u32 addr, u32 size)
{
    if (h == 0) return;
    u32 obj = pp_ld_u32(h);
    (void)pp_ld_s8(0x80144030u + pp_ld_u8(obj + 0x10) * 772u + pp_ld_u8(obj + 0x11) * 40u + 0x86u); /* $t9, unused by the callee */
    pp_call_v(0x800A1DD4u, "iiii", "pak_dirty_mark", 4, pp_ai(h), pp_ai(addr), pp_ai(size), pp_ai(1));
    pp_st_s8(0x80144030u + pp_ld_u8(obj + 0x10) * 772u + pp_ld_u8(obj + 0x11) * 40u + 0x85u, 1);
    pp_st_s8(0x80144030u + pp_ld_u8(obj + 0x10) * 772u + 0x0Bu, 1);
}

PPRet pp_thunk_pak_note_mark_dirty(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_note_mark_dirty(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_mark_dirty = { "pak_note_mark_dirty", 0x800A2504u, "iii", 'v', 32, pp_thunk_pak_note_mark_dirty, 'o' };
