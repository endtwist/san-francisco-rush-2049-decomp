/*
 * streamHandle — MusyX: services the streaming sample buffers once per
 * frame.
 *
 * Each voice has a 24-byte stream record at 0x8004FA50. For every voice in
 * streaming mode (mode 1) it reads the play position with pp_hwGetPos(). If the
 * position has moved, the stream's callback is called for the part of the
 * ring buffer that was played since the last call (in two pieces when the
 * position wrapped), to refill it, and if the callback returns non-zero that
 * part is written back from the data cache with hwFlushStream(). The new
 * position is then stored.
 *
 * Native: no record is ever in streaming mode (see below), so the callback and the flush of the original are not reachable.
 *
 * ROM: 0x8001C3CC (316 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_hwGetPos(s32 index);

void pp_streamHandle(void);

void pp_streamHandle(void)
{
    s32 i;
    assert(snd_engine_8004FA18.voice_count <= MX_COUNT(arr_8004FA50));
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        MX_CHECK(i, arr_8004FA50);
        if (arr_8004FA50[i].mode == 1) {
            /* A stream record gets mode 1 only from the stream allocation of the library, which nothing in the game calls (streamInit
             * is the one writer of the mode and writes 0), so no record has a refill callback: the callback word has no target to call
             * and the refill / flush of the played part is not reached. The play position still follows the voice. */
            arr_8004FA50[i].position = pp_hwGetPos(i);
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
