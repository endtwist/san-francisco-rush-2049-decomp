/*
 * audio_channel_priority — removes an id from the ranked lists at 0x80151690.
 *
 * The tables are 12 groups (stride 60) of three lists of five s32 ids, with
 * parallel f32 values at 0x80150F88 + 4 (group stride 96, list stride 20).
 * Every slot equal to the argument is removed: later slots of that list shift
 * up one place, the last slot gets value 0.0 and id -1, and the same position
 * is tested again. Nothing here concerns audio channels.
 *
 * ROM: 0x80094A54 (468 bytes)
 */
#include "pp_rt.h"

void pp_audio_channel_priority(s32 handle);

void pp_audio_channel_priority(s32 handle)
{
    {
        s32 outer;
        s32 slot;
        s32 index;
        u32 handles;
        u32 weights;
        s32 id;
        id = handle;
        for (outer = 0; outer < 12; outer++)
            {
                for (handle = 0; handle < 60; handle = handle + 20)
                    {
                        handles = 0x80151690u + (u32)outer * 60u + (u32)handle * 1u;
                        for (slot = 0; slot < 5; slot++)
                            {
                                if (id == pp_ld_s32(handles + (u32)slot * 4u))
                                    {
                                        weights = 0x80150F88u + (u32)outer * 96u + 4 * 1u + (u32)handle * 1u;
                                        for (index = slot; index < 4; index++)
                                            {
                                                pp_st_f32(weights + (u32)index * 4u, pp_ld_f32(weights + (u32)(index + 1) * 4u));
                                                pp_st_s32(handles + (u32)index * 4u, pp_ld_s32(handles + (u32)(index + 1) * 4u));
                                            }
                                        pp_st_f32(weights + (u32)index * 4u, 0.0f);
                                        pp_st_s32(handles + (u32)index * 4u, -1);
                                        slot--;
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_audio_channel_priority(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_channel_priority((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_channel_priority = { "audio_channel_priority", 0x80094A54u, "i", 'v', 32, pp_thunk_audio_channel_priority, 'g' };
