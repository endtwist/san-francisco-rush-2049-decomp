/* GENERATED FILE — build output of game/runtime/shims/gen_shims.py. DO NOT EDIT.
 *   function : osSetEventMesgAlt   (really osSetEventMesg (libultra 2.0, PRENMI))
 *   ROM addr : 0x80006E10   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_7a10.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

void pp_osSetEventMesgAlt(u32 event, u32 mq, u32 msg);

/* osSetEventMesgAlt @ 0x80006E10: mechanically ported by port.py */
void pp_osSetEventMesgAlt(u32 event, u32 mq, u32 msg)
{
    {
        u32 saveMask;
        u32 es;
        saveMask = pp_call_i(0x8000C4B0u, "", "__osDisableInt", 0);
        es = 0x80036710u + event * 8u;
        pp_st_u32(es + 0 /*.messageQueue*/, mq);
        pp_st_u32(es + 4 /*.message*/, msg);
        if (event == 14)
            {
                if (pp_ld_u32(0x8002C36Cu) && !pp_ld_u32(0x8002C350u))
                    {
                        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(mq), pp_ai(msg), pp_ai(0));
                    }
                pp_st_u32(0x8002C350u, 1);
            }
        pp_call_v(0x8000C520u, "i", "__osRestoreInt", 1, pp_ai(saveMask));
    }
}

PPRet pp_thunk_osSetEventMesgAlt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_osSetEventMesgAlt(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_osSetEventMesgAlt = { "osSetEventMesgAlt", 0x80006E10u, "iii", 'v', 32, pp_thunk_osSetEventMesgAlt, 'g' };
