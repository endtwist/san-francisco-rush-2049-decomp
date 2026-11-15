/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_volume_pan
 *   ROM addr : 0x80094C28   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_volume_pan.c (byte-matched; lock src/blob/audio_volume_pan.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_volume_pan.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_volume_pan(u32 identifier);

/* audio_volume_pan @ 0x80094C28: mechanically ported by port.py */
void pp_audio_volume_pan(u32 identifier)
{
    {
        u32 node;
        u32 pending;
        s32 i;
        for ((node = (u32)(pp_ld_u32((0x8012E6D8u + 8 /*List16.head*/)))); (node != ((u32)(0))); (node = (u32)(pp_ld_u32((pp_ld_u32((node + 0 /*Handle.object*/)) + 0 /*Object.next*/)))))
            {
                if ((pp_ld_u32((pp_ld_u32((node + 0 /*Handle.object*/)) + 8 /*Object.primary_id*/)) == identifier))
                    {
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                            {
                                if ((pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*Player76.handle*/)) == node))
                                    pp_st_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*Player76.handle*/), ((u32)(0)));
                            }
                        pp_call_v(0x80094A54u, "i", "audio_channel_priority", 1, pp_ai((u32)(node)));
                        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(0x8012E6D8u)), pp_ai((u32)(node)));
                        return;
                    }
            }
        for ((pending = (u32)(pp_ld_u32((0x80152020u + 8 /*List16.head*/)))); (pending != ((u32)(0))); (pending = (u32)(pp_ld_u32((pp_ld_u32((pending + 0 /*Handle.object*/)) + 0 /*Object.next*/)))))
            {
                if ((pp_ld_u32((pp_ld_u32((pending + 0 /*Handle.object*/)) + 4 /*Object.secondary_id*/)) == identifier))
                    {
                        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(0x80152020u)), pp_ai((u32)(pending)));
                        pp_st_u32((pending + 0 /*Handle.object*/), ((u32)(0)));
                        return;
                    }
            }
    }
}

PPRet pp_thunk_audio_volume_pan(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_volume_pan((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_volume_pan = { "audio_volume_pan", 0x80094C28u, "i", 'v', 32, pp_thunk_audio_volume_pan, 'g' };
