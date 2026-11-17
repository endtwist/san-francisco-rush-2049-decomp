/*
 * pak_note_mark_dirty — marks a range of a note image as modified.
 *
 * Does nothing for a zero handle. Otherwise calls pak_dirty_mark with
 * (handle, addr, size, 1) to set the dirty bytes of that range, then sets
 * the file entry's modified byte (record +0x85 + file * 40) and the
 * port's modified byte (+0x0B) so the next flush writes it back.
 *
 * ROM: 0x800A2504 (188 bytes)
 */
#include "pp_rt.h"

void pp_pak_note_mark_dirty(u32 h, u32 addr, u32 size);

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
