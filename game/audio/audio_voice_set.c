/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_voice_set
 *   ROM addr : 0x800B066C   size: 508 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_voice_set.c (byte-matched; lock src/blob/audio_voice_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_voice_set.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_voice_set(void);

/* audio_voice_set @ 0x800B066C: mechanically ported by port.py */
void pp_audio_voice_set(void)
{
    {
        u32 p;
        u32 next;
        s32 count = (s32)(0);
        u32 amount;
        f32 rate;
        for ((p = (u32)(pp_ld_u32((0x80155220u + 20 /*VoiceLists.other*/)))); p; (p = (u32)(pp_ld_u32((p + 0 /*Voice.next*/)))))
            (count++);
        (p = (u32)(pp_ld_u32((0x80155220u + 16 /*VoiceLists.active*/))));
        while (p)
            {
                if ((!pp_ld_s32((p + 32 /*Voice.enabled*/))))
                    {
                        (p = (u32)(pp_ld_u32((p + 0 /*Voice.next*/))));
                        continue;
                    }
                {
                    (rate = (f32)((((pp_ld_f32(0x8002EB90u) - pp_ld_f32((p + 8 /*Voice.start*/)))) / (((((((f32)(count)) + ((f32)(count)))) / 0x1.9000000000000p+6f) + 0x1.0000000000000p+1f)))));
                    (amount = (u32)(pp_f2i_u32((((rate * 0x1.fe00000000000p+7f) + 0x1.f800000000000p+5f)))));
                    if ((amount < ((u32)(255))))
                        {
                            pp_st_u8(((p + 28 /*Voice.bytes*/) + (u32)(3) * 1u), ((u8)((((u32)(255)) - amount))));
                            if ((((s32)(pp_ld_u8(((p + 28 /*Voice.bytes*/) + (u32)(3) * 1u)))) > 192))
                                pp_st_u8(((p + 28 /*Voice.bytes*/) + (u32)(3) * 1u), ((u8)(192)));
                            pp_call_v(0x8008C074u, "iiiiiii", "func_8008C074", 7, pp_ai((u32)(pp_ld_s32((p + 12 /*Voice.handle*/)))), pp_ai((u32)(4)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)((p + 28 /*Voice.bytes*/))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                            (p = (u32)(pp_ld_u32((p + 0 /*Voice.next*/))));
                        }
                    else
                        {
                            (next = (u32)(pp_ld_u32((p + 0 /*Voice.next*/))));
                            pp_call_v(0x8008D0C0u, "i", "func_8008D0C0", 1, pp_ai((u32)(pp_ld_s32((p + 12 /*Voice.handle*/)))));
                            pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(0x80155220u)), pp_ai((u32)(p)));
                            (p = (u32)(next));
                        }
                }
            }
    }
}

PPRet pp_thunk_audio_voice_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_voice_set();
    return r;
}
const PPPortInfo pp_info_audio_voice_set = { "audio_voice_set", 0x800B066Cu, "", 'v', 32, pp_thunk_audio_voice_set, 'g' };
