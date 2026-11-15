/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_stop
 *   ROM addr : 0x800B358C   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_stop.c (byte-matched; lock src/blob/sound_stop.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_stop.c (see docs/058). */
#include "pp_rt.h"

void pp_sound_stop(u32 voice);

/* sound_stop @ 0x800B358C: mechanically ported by port.py */
void pp_sound_stop(u32 voice)
{
    {
        s32 i;
        s32 s;
        while ((voice != ((u32)(0))))
            {
                for ((i = (s32)(0)); (i < pp_ld_s32(0x80149788u)); (i++))
                    {
                        if ((voice == pp_ld_u32((0x80149450u + (u32)(i) * 4u))))
                            break;
                    }
                if (i)
                    {
                    }
                (s = (s32)(((s32)(pp_ld_u16((voice + 52 /*Voice.slot*/))))));
                pp_st_u8(((0x80140BF0u + (u32)(s) * 32u) + 22 /*PadConfig.state*/), ((u8)(2)));
                ({ u32 _t1 = 0x80149788u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o - 1); pp_st_s32(_t1, _n); _o; });
                pp_st_u32((0x80149450u + (u32)(i) * 4u), pp_ld_u32((0x80149450u + (u32)(pp_ld_s32(0x80149788u)) * 4u)));
                pp_st_u32((0x80149450u + (u32)(pp_ld_s32(0x80149788u)) * 4u), voice);
                (voice = (u32)(pp_ld_u32((voice + 60 /*Voice.next*/))));
            }
    }
}

PPRet pp_thunk_sound_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_stop((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sound_stop = { "sound_stop", 0x800B358Cu, "i", 'v', 32, pp_thunk_sound_stop, 'g' };
