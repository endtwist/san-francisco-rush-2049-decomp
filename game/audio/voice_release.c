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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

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
                        ST(arr_80142DD8, i, id, -1);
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
        rom_osRecvMesg(0x80142728u, 0, 1);
        e = pp_snd_handle_lookup(h);
        if (e == 0)
            {
                rom_osSendMesg(0x80142728u, 0, 0);
                return;
            }
        pp_voice_slot_hook_noop(LDR(heap_800992AC_5440, e, camera));
        rom_osSendMesg(0x80142728u, 0, 0);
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
        rom_osRecvMesg(0x80142728u, 0, 1);
        e = pp_snd_handle_lookup(h);
        if (e != 0)
            {
                m = pp_snd_cmd_alloc();
                pp_st_s8(m + 2 /*Msg.type*/, 6);
                pp_st_u32(m + 4 /*Msg.ent*/, e);
                STR(heap_800992AC_5440, e, msg_count, (u8)(LDR(heap_800992AC_5440, e, msg_count) + 1));
            }
        rom_osSendMesg(0x80142728u, 0, 0);
        if (m != 0)
            {
                rom_osSendMesg(0x801427A8u, m, 0);
            }
    }
}
