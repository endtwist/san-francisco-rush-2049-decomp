/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_8010FBE0   ROM addr : 0x8010FBE0   size: 128 bytes
 *   source   : cloud/work/frontier/w9d/func_8010FBE0/best.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_8010FBE0.c. */
#include "pp_rt.h"

void pp_func_8010FBE0(u32 task);

/* func_8010FBE0 @ 0x8010FBE0: mechanically ported by port.py */
void pp_func_8010FBE0(u32 task)
{
    {
        pp_st_u32((0x80155238u + 0 /*OSScTask_s.next*/), ((u32)(0)));
        pp_st_u32(0x80155288u, 0x80152750u);
        pp_st_u32(0x8015528Cu, ((u32)(0)));
        pp_st_u32(0x80155240u, ((u32)(2)));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(0x80155248u)))), pp_ai((u32)(((u32)(task)))), pp_ai((u32)(64u)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x8002E960u)), pp_ai((u32)(((u32)(0x80155238u)))), pp_ai((u32)(1))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x8002E928u)), pp_ai((u32)(((u32)(670)))), pp_ai((u32)(1))));
    }
}

PPRet pp_thunk_func_8010FBE0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010FBE0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010FBE0 = { "func_8010FBE0", 0x8010FBE0u, "i", 'v', 32, pp_thunk_func_8010FBE0, 'g' };
