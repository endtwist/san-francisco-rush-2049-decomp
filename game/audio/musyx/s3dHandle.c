/*
 * s3dHandle — MusyX 3D sound: per-frame update of every emitter.
 *
 * Clears the start lists, then walks the emitter list (head 0x8004FD50). An
 * emitter flagged finished (0x40000) is shut down. Others get volume,
 * doppler and pan from s3d_emitter_calc(). A starting emitter either goes
 * into its group's start queue (s3d_starting_emitter_add) or starts its
 * sound effect directly with synthFXStart(); a running one is checked with
 * pp_sndFXCheck() and is keyed off when its volume reaches 0 (for emitters that
 * stop when silent) or has its volume, pan, surround pan and doppler pushed
 * to the voice with s3d_fx_params_set() and is added to its group's running
 * list. A fade-in counter is stepped while flag 0x100000 is set. At the end
 * s3d_emitters_start() starts the queued emitters.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001D084 (108 bytes)  s3d_emitter_shutdown
 * ROM: 0x8001D928 (28 bytes)  s3d_start_lists_clear
 * ROM: 0x8001DDE0 (736 bytes)  s3dHandle
 *
 * dc-const: 8002D90C=3E99999A   (the fade-in step, a rodata word compiled in)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "native/nat_s3d.h"
#include "rom_calls.h"
u32 pp_sndFXCheck(u32 value);

static void pp_s3d_emitter_shutdown(Emitter *state);
static void pp_s3d_start_lists_clear(void);
void pp_s3dHandle(void);
void (pp_s3d_emitter_calc)(const Emitter *e, f32 *vol, f32 *dop, f32 *px, f32 *py, f32 *pz);

/* s3d_emitter_shutdown @ 0x8001D084: unlinks `state` from the emitter list, drops the transient flag bits and keys its voice off */
static void pp_s3d_emitter_shutdown(Emitter *state)
{
    if (state->next != NULL)
        state->next->previous = state->previous;
    if (state->previous != NULL)
        state->previous->next = state->next;
    else
        s3d.emitter_list = state->next;
    state->flags &= 65535u;
    if (state->handle != 4294967295u)
        synthSendKeyOff(state->handle);
}

/* s3d_start_lists_clear @ 0x8001D928 */
static void pp_s3d_start_lists_clear(void)
{
    s3d.group_count = 0;
    s3d.start_queue_count = 0;
    s3d.running_entry_count = 0;
}

/* s3dHandle @ 0x8001DDE0 (the fade-in step is the rodata float 0x8002D90C, compiled in). The five results of s3d_emitter_calc are locals; the
 * original kept them in a 24-byte frame (volume at +0, pans at +4 / +8 / +12, doppler at +16), which is where the harness replay of the call
 * leaves them (nat_stage.h). A call that finds no listener leaves the pans as they were. */
void pp_s3dHandle(void)
{
    f32 volume = 0.0f, pan_x = 0.0f, pan_y = 0.0f, pan_z = 0.0f, doppler = 0.0f;
    Emitter *emitter;
    Emitter *next;
    pp_s3d_start_lists_clear();
    for (emitter = nat_emitter(s3d.emitter_list); emitter != NULL; emitter = next) {
        next = emitter->next;
        if (emitter->flags & 262144) {
            pp_s3d_emitter_shutdown(emitter);
            continue;
        }
        if (emitter->flags & 131073) {
            NAT_CALL(s3d_emitter_calc(nat_map_n64(emitter), NAT_FRAME_ADDR(24, 0), NAT_FRAME_ADDR(24, 16), NAT_FRAME_ADDR(24, 4), NAT_FRAME_ADDR(24, 8), NAT_FRAME_ADDR(24, 12)),
                     (pp_s3d_emitter_calc)(emitter, &volume, &doppler, &pan_x, &pan_y, &pan_z),
                     volume = nat_local_f32(NAT_FRAME_ADDR(24, 0)), pan_x = nat_local_f32(NAT_FRAME_ADDR(24, 4)), pan_y = nat_local_f32(NAT_FRAME_ADDR(24, 8)),
                     pan_z = nat_local_f32(NAT_FRAME_ADDR(24, 12)), doppler = nat_local_f32(NAT_FRAME_ADDR(24, 16)));
        }
        if (!(emitter->flags & 524288)) {
            if (emitter->flags & 131072) {
                if (volume == 0.0f && (emitter->flags & 4)) {
                    emitter->flags |= 524288;
                    emitter->flags &= (u32)~131072;
                } else if (emitter->flags & 1) {
                    if (s3d_starting_emitter_add(nat_map_n64(emitter), volume, pan_x, pan_y, pan_z, doppler))
                        continue;
                } else {
                    emitter->handle = (u32)synthFXStart(emitter->sound_id, 127, 64);
                    if (emitter->handle == 4294967295u) {
                        if (!(emitter->flags & 2)) {
                            emitter->flags |= 262144;
                            emitter->flags &= (u32)~131072;
                        } else {
                            continue;
                        }
                    }
                }
            } else {
                emitter->handle = (u32)pp_sndFXCheck(emitter->handle);
                if (emitter->handle == 4294967295u) {
                    if (emitter->flags & 2)
                        emitter->flags |= 131072;
                    else
                        emitter->flags |= 262144;
                }
            }
            if (emitter->handle != 4294967295u) {
                if (emitter->flags & 1)
                    s3d_running_emitter_add(nat_map_n64(emitter), volume);
                if (volume == 0.0f && (emitter->flags & 4)) {
                    synthSendKeyOff(emitter->handle);
                    emitter->handle = 4294967295u;
                    if (emitter->flags & 2)
                        emitter->flags |= 524288;
                    else
                        emitter->flags |= 262144;
                } else {
                    s3d_fx_params_set(nat_map_n64(emitter), volume, pan_x, pan_y, pan_z, doppler);
                }
            }
            if (emitter->flags & 1048576) {
                emitter->fade = emitter->fade + 0.3f;
                if (emitter->fade >= 1.0f)
                    emitter->flags &= (u32)~1048576;
            }
        } else if (volume != 0.0f) {
            emitter->flags &= (u32)~524288;
            emitter->flags |= 131072;
        }
    }
    s3d_emitters_start();
}

PPRet pp_thunk_s3dHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3dHandle();
    return r;
}
const PPPortInfo pp_info_s3dHandle = { "s3dHandle", 0x8001DDE0u, "", 'v', 32, pp_thunk_s3dHandle, 'g' };
