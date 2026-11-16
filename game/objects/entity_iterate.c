/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : entity_iterate   ROM addr 0x800C69C0   size 224 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              entity_iterate); the src/game/game.c draft diverges (oracle FAIL) and
 *              the work/ attempt is an empty stub.
 *   what     : if input_deadzone_apply(target, pos, scratch, 0.5f, 1, 6) reports a
 *              hit, move pos a quarter of the way toward target (the delta vector is
 *              passed through func_8008E0B8 first, which may rewrite it). Returns 0.
 *   note     : 0.5f goes to input_deadzone_apply as raw bits in $a3 (lui a3,0x3f00).
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

s32 pp_entity_iterate(u32 pos, u32 target);

/* entity_iterate @ 0x800C69C0: hand decompiled (wave2/loop) */
s32 pp_entity_iterate(u32 pos, u32 target)
{
    PP_FRAME(_fp, 0x40);
    const u32 vec = _fp + 0, scratch = _fp + 0x10;
    u32 hit = pp_call_i(0x800ADD58u, "iiiiii", "input_deadzone_apply", 6, pp_ai(target), pp_ai(pos), pp_ai(scratch),
                        pp_ai(0x3F000000u), pp_ai(1), pp_ai(6));
    if (hit != 0) {
        pp_st_f32(vec + 0, pp_ld_f32(target + 0) - pp_ld_f32(pos + 0));
        pp_st_f32(vec + 4, pp_ld_f32(target + 4) - pp_ld_f32(pos + 4));
        pp_st_f32(vec + 8, pp_ld_f32(target + 8) - pp_ld_f32(pos + 8));
        pp_call_v(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai(vec));
        f32 py = pp_ld_f32(pos + 4);
        pp_st_f32(pos + 0, pp_ld_f32(vec + 0) * 0.25f + pp_ld_f32(pos + 0));
        f32 pz = pp_ld_f32(pos + 8);
        pp_st_f32(pos + 4, pp_ld_f32(vec + 4) * 0.25f + py);
        pp_st_f32(pos + 8, pp_ld_f32(vec + 8) * 0.25f + pz);
    }
    return 0;
}

PPRet pp_thunk_entity_iterate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_entity_iterate((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_iterate = { "entity_iterate", 0x800C69C0u, "ii", 'i', 32, pp_thunk_entity_iterate, 'o' };
