/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_channel_reset
 *   ROM addr : 0x80094FE8   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_channel_reset.c (byte-matched; lock src/blob/audio_channel_reset.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_channel_reset.c (see docs/058). */
#include "pp_rt.h"

static s8 pp_controller_present(u8 port);
s32 pp_audio_channel_reset(u32 spr);

static /* controller_present @ 0x00000000: mechanically ported by port.py */
s8 pp_controller_present(u8 port)
{
    {
        return pp_ld_s8(((0x80144030u + (u32)(port) * 772u) + 6 /*.present*/));
    }
}

/* audio_channel_reset @ 0x80094FE8: mechanically ported by port.py */
s32 pp_audio_channel_reset(u32 spr)
{
    {
        s32 i;
        s32 flag;
        (flag = (s32)(1));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                if ((((s32)(pp_controller_present(pp_ld_u8(((0x8014A118u + (u32)(i) * 76u) + 1 /*.port*/))))) == 0))
                    {
                        (flag = (s32)(0));
                    }
            }
        if ((flag != ((s32)(pp_ld_s8((spr + 26 /*.unk1A*/))))))
            {
                pp_st_s8((spr + 26 /*.unk1A*/), ((s8)(flag)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(spr)));
            }
        return 1;
    }
}

PPRet pp_thunk_audio_channel_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_audio_channel_reset((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_channel_reset = { "audio_channel_reset", 0x80094FE8u, "i", 'i', 32, pp_thunk_audio_channel_reset, 'g' };
