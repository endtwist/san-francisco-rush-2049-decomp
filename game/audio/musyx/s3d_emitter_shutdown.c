/*
 * s3d_emitter_shutdown — MusyX 3D sound: removes an emitter.
 *
 * Unlinks it from the emitter list (head 0x8004FD50), keeps only the low 16
 * flag bits and, if it has a voice, keys it off with pp_synthSendKeyOff().
 *
 * ROM: 0x8001D084 (108 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 pp_synthSendKeyOff(u32 key);

void pp_s3d_emitter_shutdown(Emitter *state);

/* s3d_emitter_shutdown @ 0x8001D084: unlinks `state` from the emitter list, drops the transient flag bits and keys its voice off */
void pp_s3d_emitter_shutdown(Emitter *state)
{
    if (state->next != NULL)
        state->next->previous = state->previous;
    if (state->previous != NULL)
        state->previous->next = state->next;
    else
        s3d.emitter_list = state->next;
    state->flags &= 65535u;
    if (state->handle != 4294967295u)
        pp_synthSendKeyOff(state->handle);
}

PPRet pp_thunk_s3d_emitter_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3d_emitter_shutdown((Emitter *)nat_obj_at(NAT_SID_Emitter, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_s3d_emitter_shutdown = { "s3d_emitter_shutdown", 0x8001D084u, "i", 'v', 32, pp_thunk_s3d_emitter_shutdown, 'g' };
