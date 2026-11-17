/*
 * voice_release — releases (frees) a voice by handle.
 *
 * Under the sound lock (0x80142728), looks the handle up and does nothing
 * if it is stale. Otherwise calls the empty slot hook, unlocks and runs
 * snd_free (ROM 0x80091C04): under the lock it takes a command from the
 * pool at 0x80142DD8 (snd_cmd_alloc, ROM 0x80091B00: the first unused of
 * 128 24-byte slots), sets it to type 6 (free sound) for the node, counts
 * it in the node's message count (+26), then posts it to the sound thread
 * queue 0x801427A8. snd_handle_lookup is ROM 0x80091BA8.
 *
 * ROM: 0x800BF024 (128 bytes)
 */
#include "pp_rt.h"

static u32 pp_snd_handle_lookup(s32 h);
static void pp_voice_slot_hook_noop(u32 c);
static u32 pp_snd_cmd_alloc(void);
void pp_voice_release(s32 h);
static void pp_snd_free(s32 h);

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

static
void pp_voice_slot_hook_noop(u32 c)
{
    {
        if (c)
            {
            }
        /* if (0) block dropped */
    }
}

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

void pp_voice_release(s32 h)
{
    {
        u32 e;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        e = pp_snd_handle_lookup(h);
        if (e == 0)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                return;
            }
        pp_voice_slot_hook_noop(pp_ld_u32(e + 64 /*Entity.cam*/));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        pp_snd_free(h);
    }
}

PPRet pp_thunk_voice_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_release((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_release = { "voice_release", 0x800BF024u, "i", 'v', 32, pp_thunk_voice_release, 'g' };

static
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
