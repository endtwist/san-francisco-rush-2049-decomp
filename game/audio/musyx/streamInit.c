/*
 * streamInit — MusyX: marks every stream record (24 bytes each from
 * 0x8004FA50, one per voice) as unused by clearing its mode byte.
 *
 * ROM: 0x8001C390 (60 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_streamInit(void)
{
    u32 n = LD(snd_engine.voice_count);
    u32 p = 0x8004FA50u, end;
    if ((s32)n <= 0)
        return;
    end = p + n * 0x18u;
    do {                                  /* do-while as in the ROM (sltu after the step) */
        p += 0x18u;
        pp_st_u8(p - 0x18u, 0);
    } while (p < end);
}

PPRet pp_thunk_streamInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_streamInit();
    return r;
}
const PPPortInfo pp_info_streamInit = { "streamInit", 0x8001C390u, "", 'v', 32, pp_thunk_streamInit, 'o' };
