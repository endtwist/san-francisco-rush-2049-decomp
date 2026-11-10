/* gamecore/wave2/musyx/overrides/audio_fade_control.c — HAND decompilation (wave 2, batch musyx).
 *   function : audio_fade_control   ROM addr 0x800953CC   size 212
 *   why      : the decomp draft (src/game/game.c) and every attempt describe a different
 *              function (channel fade with float args); the ROM body is an -O3 IPA group
 *              internal taking ONE register parameter s4 (an entity/list node) and
 *              unlinking matching nodes from the list at 0x80146160 into the free list at
 *              0x80146138. Written against the disassembly (tools/port2/musyx/mdisasm.py).
 *   params   : (s4) — capture argmap `args=s4`. Clobbers s0-s3 (IPA; not observable in RDRAM).
 *   callees  : func_8009211C (list unlink: a0 list, a1 node), func_80091FBC (list insert:
 *              a0 list, a1 node, a2 list->8).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_audio_fade_control(u32 s4)
{
    const u32 active = 0x80146160u, freel = 0x80146138u;
    u32 v1 = pp_ld_u8(s4 + 8);
    if (v1 != 4 && v1 == 2) {
        u32 v0 = pp_ld_u32(s4 + 0xC);
        if (pp_ld_s8(v0 + 1) == 0) {
            u32 s0 = pp_ld_u32(active + 0xC);
            while (s0) {
                u32 t7 = pp_ld_u32(s0 + 0xC);
                u32 s1 = pp_ld_u32(s0 + 4);
                if (v0 == t7) {
                    pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai(active), pp_ai(s0));
                    pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai(freel), pp_ai(s0),
                              pp_ai(pp_ld_u32(freel + 8)));
                    v0 = pp_ld_u32(s4 + 0xC);
                }
                s0 = s1;
            }
            pp_st_u8(v0, 0);
            pp_st_u32(v0 + 8, 0);
            pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai(freel), pp_ai(s4),
                      pp_ai(pp_ld_u32(freel + 8)));
            return;
        }
    }
    pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai(active), pp_ai(s4),
              pp_ai(pp_ld_u32(active + 8)));
}

PPRet pp_thunk_audio_fade_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_audio_fade_control(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_fade_control = { "audio_fade_control", 0x800953CCu, "i", 'v', 32, pp_thunk_audio_fade_control, 'o' };
