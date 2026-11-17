/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : leaderboard_update
 *   ROM addr : 0x800BF148   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_entity_helpers_a10/group.c (byte-matched; lock src/blob/groups/codex_entity_helpers_a10/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voice_is_playing.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_snd_handle_lookup(s32 h);
static void pp_voice_slot_hook_noop(u32 c);
s32 pp_voice_is_playing(s32 h);
static s32 pp_voice_playing_check(s32 h);

static /* snd_handle_lookup @ 0x80091BA8: mechanically ported by port.py */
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

static /* voice_slot_hook_noop @ 0x800BF01C: mechanically ported by port.py */
void pp_voice_slot_hook_noop(u32 c)
{
    {
        if (c)
            {
            }
        /* if (0) block dropped */
    }
}

/* leaderboard_update @ 0x800BF148: mechanically ported by port.py */
s32 pp_voice_is_playing(s32 h)
{
    {
        u32 e;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        e = pp_snd_handle_lookup(h);
        if (e == 0)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                return 0;
            }
        pp_voice_slot_hook_noop(pp_ld_u32(e + 64 /*Entity.cam*/));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        return pp_voice_playing_check(h);
    }
}

PPRet pp_thunk_voice_is_playing(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_is_playing((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_is_playing = { "voice_is_playing", 0x800BF148u, "i", 'i', 32, pp_thunk_voice_is_playing, 'g' };

static /* results_time_display @ 0x800BF0A4: mechanically ported by port.py */
s32 pp_voice_playing_check(s32 h)
{
    {
        s32 r;
        u32 e;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        e = pp_snd_handle_lookup(h);
        if (e != 0)
            {
                if (pp_ld_s32(e + 16 /*Entity.state*/) == 1 || pp_ld_s32(e + 16 /*Entity.state*/) == 3)
                    {
                        r = 1;
                    }
                else
                    if (pp_ld_s32(e + 16 /*Entity.state*/) != 2)
                        {
                            r = 0;
                        }
                    else
                        {
                            r = (s32)pp_call_i(0x800987E8u, "i", "voice_is_active", 1, pp_ai((u32)pp_ld_s32(e + 60 /*Entity.link*/)));
                        }
            }
        else
            {
                r = 0;
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        return r;
    }
}
