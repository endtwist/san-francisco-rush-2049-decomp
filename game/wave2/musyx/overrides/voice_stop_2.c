/* gamecore/wave2/musyx/overrides/voice_stop_2.c — HAND decompilation (wave 2, batch musyx).
 *   function : voice_stop_2   ROM addr 0x800B4738   size 224
 *   why      : every C candidate is an empty stub or reads the wrong inputs: the ROM
 *              function is an -O3 IPA group internal that takes a REGISTER parameter
 *              t0 (pointer to the object-pointer cell) besides a0 (code byte) and a2
 *              (signed byte value). Written against the disassembly
 *              (tools/port2/musyx/mdisasm.py voice_stop_2).
 *   params   : (a0, a2, t0) — capture argmap `args=a0,a2,t0` (gamecore/wave2/musyx/argmaps.txt).
 *   callees  : format_string_parse 0x800B466C (a0,a1; preserves a2/a3/t0 — checked in its
 *              disassembly), slot_state_lookup 0x800A2504 (a0,a1,a2).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_voice_stop_2(u32 a0, u32 a2, u32 t0)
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
    u32 v0 = pp_call_i(0x800B466Cu, "iiii", "format_string_parse", 4,
                       pp_ai(obj + 0x4C), pp_ai(0x10), pp_ai((u32)val), pp_ai(obj));
    pp_st_u32(obj + 0x48, v0);
    t9 = pp_ld_u32(t0);
    pp_call_v(0x800A2504u, "iiii", "slot_state_lookup", 4,
              pp_ai(pp_ld_u32(t9 + 8)), pp_ai(obj + 0x48), pp_ai(0x14), pp_ai(obj));
}

PPRet pp_thunk_voice_stop_2(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_voice_stop_2(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_voice_stop_2 = { "voice_stop_2", 0x800B4738u, "iii", 'v', 32, pp_thunk_voice_stop_2, 'o' };
