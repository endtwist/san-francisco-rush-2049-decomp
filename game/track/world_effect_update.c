/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : world_effect_update   ROM addr : 0x800EE8B4   size: 456 bytes
 *   source   : cloud/work/frontier/w10f/world_effect_update/best.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/world_effect_update.c. */
#include "pp_rt.h"

void pp_world_effect_update(void);

/* world_effect_update @ 0x800EE8B4: mechanically ported by port.py */
void pp_world_effect_update(void)
{
    {
        pp_st_u32(0x8015F738u, ((u32)(0)));
        pp_st_u32(0x80161380u, ((u32)(0)));
        pp_st_u32(0x80161398u, ((u32)(0)));
        pp_st_u32(0x801613A4u, ((u32)(0)));
        pp_st_f32(0x80154188u, 0x1.6800000000000p+6f);
        while ((pp_ld_s32(0x80000300u) == 0))
            {
            }
        pp_call_v(0x80001B44u, "iiii", "viewport_setup", 4, pp_ai((u32)(pp_ld_s32(0x80000300u))), pp_ai((u32)(((s32)pp_call_i(0x80001DFCu, "", "get_tv_offset", 0)))), pp_ai((u32)(pp_ld_u32(0x8002AFC0u))), pp_ai((u32)(pp_ld_u32(0x8002AFC4u))));
        pp_st_u32(0x8002EBB0u, pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(140832))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(pp_ld_u32(0x8002EBB0u))), pp_ai((u32)(0)));
        pp_st_u32(0x80156CECu, pp_call_i(0x800CC3C0u, "ii", "sound_play_menu", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(140832))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(pp_ld_u32(0x80156CECu))), pp_ai((u32)(0)));
        pp_st_u32(0x80157240u, pp_call_i(0x800CC3C0u, "ii", "sound_play_menu", 2, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)(140832))))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(pp_ld_u32(0x80157240u))), pp_ai((u32)(0)));
        pp_st_u32(((0x80156BE0u + (u32)(0) * 128u) + 124 /*Record128.buffer*/), pp_st_u32(0x80156CECu, ((u32)(((((((u32)(pp_ld_u32(0x80156CECu))) + ((u32)(32)))) & (~63u)))))));
        pp_st_u32(0x8002EBB0u, ((u32)(((((((u32)(pp_ld_u32(0x8002EBB0u))) + ((u32)(32)))) & (~63u))))));
        pp_st_u32(((0x80156BE0u + (u32)(1) * 128u) + 124 /*Record128.buffer*/), pp_st_u32(0x80157240u, ((u32)(((((((u32)(pp_ld_u32(0x80157240u))) + ((u32)(32)))) & (~63u)))))));
        pp_st_s16(((0x80156BE0u + (u32)(0) * 128u) + 92 /*Record128.kind*/), ((s16)(2)));
        pp_st_s16(((0x80156BE0u + (u32)(1) * 128u) + 92 /*Record128.kind*/), ((s16)(2)));
        pp_st_u32(((0x80156BE0u + (u32)(0) * 128u) + 88 /*Record128.resource*/), ((u32)(0x800586D0u)));
        pp_st_u32(((0x80156BE0u + (u32)(1) * 128u) + 88 /*Record128.resource*/), ((u32)(0x8006A090u)));
        pp_st_u32(0x8015B250u, ((u32)(0x800586D0u)));
        pp_st_u32(0x8015B260u, ((u32)(((u32)(((u32)(pp_ld_u32(0x8015B250u)))) + (u32)(1728) * 1u))));
        pp_st_u32(0x801497C8u, ((u32)(((u32)(((u32)(pp_ld_u32(0x8015B250u)))) + (u32)(40128) * 1u))));
        pp_st_u32(0x801497F4u, pp_ld_u32(0x801497C8u));
        pp_call_v(0x800A5B3Cu, "", "func_800A5B3C", 0);
        pp_call_v(0x800A5488u, "", "func_800A5488", 0);
        pp_call_v(0x800B82C8u, "", "particle_velocity_set", 0);
    }
}

PPRet pp_thunk_world_effect_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_world_effect_update();
    return r;
}
const PPPortInfo pp_info_world_effect_update = { "world_effect_update", 0x800EE8B4u, "", 'v', 32, pp_thunk_world_effect_update, 'g' };
