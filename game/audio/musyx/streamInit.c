/*
 * streamInit — MusyX: marks every stream record (24 bytes each from
 * 0x8004FA50, one per voice) as unused by clearing its mode byte.
 *
 * ROM: 0x8001C390 (60 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_streamInit(void)
{
    s32 i;
    assert(snd_engine_8004FA18.voice_count <= MX_COUNT(arr_8004FA50));
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        arr_8004FA50[i].mode = 0;
    }
}
