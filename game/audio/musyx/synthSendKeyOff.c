/*
 * synthSendKeyOff — MusyX: sends a key-off to a sound.
 *
 * When the engine is running, looks up the voice chain of the public id
 * `key` and sets the key-off flag (bit 8 of offset 0x24) on each of its
 * voices. Returns 0 if any voice was found, otherwise -1.
 *
 * ROM: 0x8001B8C4 (164 bytes)
 */
#include "pp_rt.h"

s32 pp_synthSendKeyOff(u32 key);

s32 pp_synthSendKeyOff(u32 key)
{
    {
        u32 index;
        s32 result;
        result = -1;
        if (pp_ld_u8(0x8002C630u))
            {
                key = (u32)(s32)pp_call_i(0x8001EDF4u, "i", "vidGetInternalId", 1, pp_ai(key));
                while (key != 4294967295u)
                    {
                        index = key & 255;
                        if (pp_ld_u32(0x8004BEB8u + index * 416u + 96 /*VoiceState_80019C8C.identifier*/) == key)
                            {
                                pp_st_u32(0x8004BEB8u + index * 416u + 36 /*VoiceState_80019C8C.flags*/, pp_ld_u32(0x8004BEB8u + index * 416u + 36 /*VoiceState_80019C8C.flags*/) | 8);
                                result = 0;
                            }
                        key = pp_ld_u32(0x8004BEB8u + index * 416u + 16 /*VoiceState_80019C8C.child*/);
                    }
            }
        return result;
    }
}

PPRet pp_thunk_synthSendKeyOff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synthSendKeyOff(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthSendKeyOff = { "synthSendKeyOff", 0x8001B8C4u, "i", 'i', 32, pp_thunk_synthSendKeyOff, 'g' };
