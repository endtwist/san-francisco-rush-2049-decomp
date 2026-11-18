/*
 * streamHandle — MusyX: services the streaming sample buffers once per
 * frame.
 *
 * Each voice has a 24-byte stream record at 0x8004FA50. For every voice in
 * streaming mode (mode 1) it reads the play position with hwGetPos(). If the
 * position has moved, the stream's callback is called for the part of the
 * ring buffer that was played since the last call (in two pieces when the
 * position wrapped), to refill it, and if the callback returns non-zero that
 * part is written back from the data cache with hwFlushStream(). The new
 * position is then stored.
 *
 * ROM: 0x8001C3CC (316 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_streamHandle(void);

void pp_streamHandle(void)
{
    s32 i;
    u32 position;
    assert(snd_engine_8004FA18.voice_count <= MX_COUNT(arr_8004FA50));
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        MX_CHECK(i, arr_8004FA50);
        if (arr_8004FA50[i].mode == 1) {
            position = hwGetPos(i);
            if (position != arr_8004FA50[i].position) {
                if (position > arr_8004FA50[i].position) {
                    if ((s32)pp_call_i(arr_8004FA50[i].callback, "iiiii", "indirect", 5, pp_ai(arr_8004FA50[i].buffer + arr_8004FA50[i].position * 2u), pp_ai(position - arr_8004FA50[i].position), pp_ai(0), pp_ai(0), pp_ai(arr_8004FA50[i].context))) {
                        hwFlushStream(arr_8004FA50[i].buffer + arr_8004FA50[i].position * 2u, position - arr_8004FA50[i].position);
                    }
                } else {
                    if ((s32)pp_call_i(arr_8004FA50[i].callback, "iiiii", "indirect", 5, pp_ai(arr_8004FA50[i].buffer + arr_8004FA50[i].position * 2u), pp_ai(arr_8004FA50[i].samples - arr_8004FA50[i].position), pp_ai(arr_8004FA50[i].buffer), pp_ai(position), pp_ai(arr_8004FA50[i].context))) {
                        hwFlushStream(arr_8004FA50[i].buffer + arr_8004FA50[i].position * 2u, arr_8004FA50[i].samples - arr_8004FA50[i].position);
                        hwFlushStream(arr_8004FA50[i].buffer, position);
                    }
                }
            }
            arr_8004FA50[i].position = position;
        }
    }
}

PPRet pp_thunk_streamHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_streamHandle();
    return r;
}
const PPPortInfo pp_info_streamHandle = { "streamHandle", 0x8001C3CCu, "", 'v', 32, pp_thunk_streamHandle, 'g' };
