/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : gfx_setup_e700   ROM addr : 0x800954A8   size: 128 bytes
 *   source   : cloud/work/ipa-groups/codex_audio_queue_a31/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/gfx_setup_e700.c. */
#include "pp_rt.h"

void pp_gfx_setup_e700(s32 value);

/* gfx_setup_e700 @ 0x800954A8: mechanically ported by port.py */
void pp_gfx_setup_e700(s32 value)
{
    {
        u32 node = (u32)(pp_ld_u32((0x80146138u + 12 /*List.head*/)));
        pp_st_u8((node + 9 /*Node.busy*/), ((u8)(0)));
        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(0x80146138u)), pp_ai((u32)(node)));
        pp_st_u8((node + 8 /*Node.kind*/), ((u8)(4)));
        pp_st_u32((node + 12 /*Node.entry*/), ((u32)(0)));
        pp_st_f32((node + 16 /*Node.value*/), ((f32)(value)));
        pp_call_v(0x800953CCu, "i", "audio_fade_control", 1, pp_ai((u32)(node)));
    }
}

PPRet pp_thunk_gfx_setup_e700(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gfx_setup_e700((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_gfx_setup_e700 = { "gfx_setup_e700", 0x800954A8u, "i", 'v', 32, pp_thunk_gfx_setup_e700, 'g' };
