/*
 * voice_is_playing — tells whether a voice handle is playing.
 *
 * Takes the sound lock (message queue 0x80142728), looks the handle up in
 * the sound node table and returns 0 if it is stale. Otherwise calls the
 * empty slot hook on the node's slot, releases the lock and returns
 * voice_playing_check(handle), which takes the lock again.
 * Static helper copies in this file: snd_handle_lookup (ROM 0x80091BA8:
 * node at *0x80110244 + (handle & 0x80146104) * 68, valid only if its id
 * at +12 equals the handle), voice_slot_hook_noop (ROM 0x800BF01C) and
 * voice_playing_check (ROM 0x800BF0A4).
 *
 * ROM: 0x800BF148 (128 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static u32 pp_snd_handle_lookup(s32 h);
static void pp_voice_slot_hook_noop(u32 c);
s32 pp_voice_is_playing(s32 h);
static s32 pp_voice_playing_check(s32 h);

static
u32 pp_snd_handle_lookup(s32 h)
{
    {
        if (h == -1)
            {
                return 0;
            }
        if (pp_ld_s32(LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u + 12 /*Entity.id*/) != h)
            {
                return 0;
            }
        return LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u;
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

s32 pp_voice_is_playing(s32 h)
{
    {
        u32 e;
        rom_osRecvMesg(0x80142728u, 0, 1);
        e = pp_snd_handle_lookup(h);
        if (e == 0)
            {
                rom_osSendMesg(0x80142728u, 0, 0);
                return 0;
            }
        pp_voice_slot_hook_noop(LDR(heap_800992AC_5440, e, camera));
        rom_osSendMesg(0x80142728u, 0, 0);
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

static
s32 pp_voice_playing_check(s32 h)
{
    {
        s32 r;
        u32 e;
        rom_osRecvMesg(0x80142728u, 0, 1);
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
                            r = voice_is_active(pp_ld_s32(e + 60 /*Entity.link*/));
                        }
            }
        else
            {
                r = 0;
            }
        rom_osSendMesg(0x80142728u, 0, 0);
        return r;
    }
}
