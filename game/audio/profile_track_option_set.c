/*
 * profile_track_option_set — stores one signed-byte setting in a save block and marks
 * it dirty.
 *
 * Takes a setting code (a0, low byte), a signed byte value (a2) and, in
 * register t0, a pointer to a cell holding the owner pointer. Codes
 * 0x15..0x1F select one of ten byte fields at obj+0x50..obj+0x59 (code
 * 0x19 and codes outside the range do nothing). If the value differs from
 * the stored byte it is stored, the 16-byte block at obj+0x4C is
 * checksummed (ROM 0x800B466C) into the word at obj+0x48, and the 0x14
 * bytes from obj+0x48 are marked dirty in the owner's note image (ROM
 * 0x800A2504).
 * The ROM routine is an internal function of an -O3 inlined group: it
 * takes t0 as a register parameter besides a0 and a2, so this version is
 * written against the disassembly (jump table at 0x80123C38).
 *
 * ROM: 0x800B4738 (224 bytes)
 */
#include "pp_rt.h"

void pp_profile_track_option_set(u32 a0, u32 a2, u32 t0)
{
    u32 t9 = pp_ld_u32(t0);
    u32 code = a0 & 0xFF;
    s32 val = (s8)a2;                                   /* sll 24 / sra 24 */
    u32 obj = pp_ld_u32(pp_ld_u32(t9 + 0x2C));          /* a3 */
    u32 idx = code - 0x15;
    u32 p;
    if (idx >= 11) return;
    switch (idx) {                                      /* jump table @0x80123C38 */
    case 0: p = obj + 0x50; break;
    case 1: p = obj + 0x51; break;
    case 2: p = obj + 0x52; break;
    case 3: p = obj + 0x53; break;
    case 4: return;                                     /* code 0x19 -> epilogue */
    case 5: p = obj + 0x54; break;
    case 6: p = obj + 0x55; break;
    case 7: p = obj + 0x56; break;
    case 8: p = obj + 0x57; break;
    case 9: p = obj + 0x58; break;
    default: p = obj + 0x59; break;
    }
    if (val == pp_ld_s8(p)) return;
    pp_st_s8(p, (s8)val);                               /* delay slot: before the call */
    u32 v0 = pp_call_i(0x800B466Cu, "iiii", "pak_block_checksum", 4,
                       pp_ai(obj + 0x4C), pp_ai(0x10), pp_ai((u32)val), pp_ai(obj));
    pp_st_u32(obj + 0x48, v0);
    t9 = pp_ld_u32(t0);
    pp_call_v(0x800A2504u, "iiii", "pak_note_mark_dirty", 4,
              pp_ai(pp_ld_u32(t9 + 8)), pp_ai(obj + 0x48), pp_ai(0x14), pp_ai(obj));
}

PPRet pp_thunk_profile_track_option_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_track_option_set(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_option_set = { "profile_track_option_set", 0x800B4738u, "iii", 'v', 32, pp_thunk_profile_track_option_set, 'o' };
