/*
 * snd_free — posts sound command 6 (free sound) for a sound handle.
 *
 * Under the command lock 0x80142728 it looks the handle up (snd_handle_lookup);
 * if it is live it allocates a command block with opcode 6 and the node at +4,
 * and increments the node's pending-command count (+26). After releasing the
 * lock the block is sent to the sound thread's queue 0x801427A8. A stale or -1
 * handle posts nothing.
 *
 * ROM: 0x80091C04 (160 bytes)
 */
#include "pp_rt.h"

static u32 pp_snd_handle_lookup(s32 h);
static u32 pp_snd_cmd_alloc(void);
void pp_snd_free(s32 h);

/* Maps a sound handle to its 68-byte node, or 0 if the handle is stale (ROM 0x80091BA8). */
static
u32 pp_snd_handle_lookup(s32 h)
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

/* Takes a free 24-byte command block from the pool, or 0 if none is free (ROM 0x80091B00). */
static
u32 pp_snd_cmd_alloc(void)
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

void pp_snd_free(s32 h)
{
    {
        u32 m = 0;
        u32 e;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        e = pp_snd_handle_lookup(h);
        if (e != 0)
            {
                m = pp_snd_cmd_alloc();
                pp_st_s8(m + 2 /*Msg.type*/, 6);
                pp_st_u32(m + 4 /*Msg.ent*/, e);
                pp_st_u8(e + 26 /*Entity.msgCount*/, (u8)(pp_ld_u8(e + 26 /*Entity.msgCount*/) + 1));
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        if (m != 0)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(m), pp_ai(0));
            }
    }
}

PPRet pp_thunk_snd_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_free((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_free = { "snd_free", 0x80091C04u, "i", 'v', 32, pp_thunk_snd_free, 'g' };
