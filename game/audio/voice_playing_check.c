/*
 * voice_playing_check — tells whether a voice handle is playing.
 *
 * Under the sound lock (0x80142728), looks the handle up (snd_handle_lookup,
 * ROM 0x80091BA8). Returns 0 for a stale handle. By the node's state (+16):
 * 1 or 3 means playing; 2 means playing only if voice_is_active reports
 * the voice id linked at +60 as live; any other state is not playing.
 *
 * ROM: 0x800BF0A4 (164 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_snd.h"
#include "rom_calls.h"
s32 pp_voice_is_active(s32 id);

s32 pp_voice_playing_check(s32 arg0);

s32 pp_voice_playing_check(s32 arg0)
{
    s32 result;
    heap_800992AC_5440 *node;
    nat_snd_lock_take();
    {
        u32 found = (u32)snd_handle_lookup(arg0);
        node = found != 0 ? (heap_800992AC_5440 *)nat_obj_at(NAT_SID_heap_800992AC_5440, found) : NULL;
    }
    if (node != NULL) {
        if (node->state_s32 == 1 || node->state_s32 == 3)
            result = 1;
        else if (node->state_s32 != 2)
            result = 0;
        else
            result = pp_voice_is_active(node->voice_link);
    } else {
        result = 0;
    }
    nat_snd_lock_give();
    return result;
}

PPRet pp_thunk_voice_playing_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_playing_check((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_playing_check = { "voice_playing_check", 0x800BF0A4u, "i", 'i', 32, pp_thunk_voice_playing_check, 'g' };
