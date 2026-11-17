/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scheduler_recv
 *   ROM addr : 0x80091C04   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: boot_sched
 *   source   : SFRush2049-decomp/src/blob/groups/entity_lookup/group.c (byte-matched; lock src/blob/groups/entity_lookup/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/scheduler_recv.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80091BA8(s32 h);
static u32 pp_func_80091B00(void);
void pp_scheduler_recv(s32 h);

static /* func_80091BA8 @ 0x80091BA8: mechanically ported by port.py */
u32 pp_func_80091BA8(s32 h)
{
    {
        if (h == -1)
            {
                return 0;
            }
        if (pp_ld_s32(pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u + 12 /*Entity.id*/) != h)
            {
                return 0;
            }
        return pp_ld_u32(0x80110244u) + (u32)(h & pp_ld_s32(0x80146104u)) * 68u;
    }
}

static /* func_80091B00 @ 0x80091B00: mechanically ported by port.py */
u32 pp_func_80091B00(void)
{
    {
        s32 i;
        for (i = 0; i < 128; i++)
            {
                if (pp_ld_s8(0x80142DD8u + (u32)i * 24u + 3 /*Msg.used*/) == 0)
                    {
                        pp_st_s8(0x80142DD8u + (u32)i * 24u + 3 /*Msg.used*/, 1);
                        pp_st_s16(0x80142DD8u + (u32)i * 24u + 0 /*Msg.id*/, -1);
                        return 0x80142DD8u + (u32)i * 24u;
                    }
            }
        return 0;
    }
}

/* scheduler_recv @ 0x80091C04: mechanically ported by port.py */
void pp_scheduler_recv(s32 h)
{
    {
        u32 m = 0;
        u32 e;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        e = pp_func_80091BA8(h);
        if (e != 0)
            {
                m = pp_func_80091B00();
                pp_st_s8(m + 2 /*Msg.type*/, 6);
                pp_st_u32(m + 4 /*Msg.ent*/, e);
                pp_st_u8(e + 26 /*Entity.msgCount*/, (u8)(pp_ld_u8(e + 26 /*Entity.msgCount*/) + 1));
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        if (m != 0)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801427A8u), pp_ai(m), pp_ai(0));
            }
    }
}

PPRet pp_thunk_scheduler_recv(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scheduler_recv((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scheduler_recv = { "scheduler_recv", 0x80091C04u, "i", 'v', 32, pp_thunk_scheduler_recv, 'g' };
