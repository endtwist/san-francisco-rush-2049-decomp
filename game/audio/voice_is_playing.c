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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_snd.h"
#include "rom_calls.h"
s32 pp_voice_is_active(s32 id);

s32 pp_voice_is_playing(s32 h);
static s32 pp_voice_playing_check(s32 h);

/* The live node of a handle, or NULL (the same lookup as snd_handle_lookup.c). */
static heap_800992AC_5440 *snd_node_find(s32 h)
{
    heap_800992AC_5440 *node;
    if (h == -1)
        return NULL;
    node = snd_node_slot((u32)(h & snd_handle.index_mask));
    if ((s32)node->tag != h)
        return NULL;
    return node;
}

s32 pp_voice_is_playing(s32 h)
{
    heap_800992AC_5440 *node;
    rom_osRecvMesg(0x80142728u, 0, 1);
    node = snd_node_find(h);
    if (node == NULL) {
        rom_osSendMesg(0x80142728u, 0, 0);
        return 0;
    }
    rom_osSendMesg(0x80142728u, 0, 0);
    return pp_voice_playing_check(h);
}

PPRet pp_thunk_voice_is_playing(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_is_playing((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_is_playing = { "voice_is_playing", 0x800BF148u, "i", 'i', 32, pp_thunk_voice_is_playing, 'g' };

static s32 pp_voice_playing_check(s32 h)
{
    s32 r;
    heap_800992AC_5440 *node;
    rom_osRecvMesg(0x80142728u, 0, 1);
    node = snd_node_find(h);
    if (node != NULL) {
        if (node->state_s32 == 1 || node->state_s32 == 3)
            r = 1;
        else if (node->state_s32 != 2)
            r = 0;
        else
            r = pp_voice_is_active(node->voice_link);
    } else {
        r = 0;
    }
    rom_osSendMesg(0x80142728u, 0, 0);
    return r;
}
