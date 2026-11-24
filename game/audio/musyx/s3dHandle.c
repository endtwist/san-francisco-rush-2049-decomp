/*
 * s3dHandle — MusyX 3D sound: per-frame update of every emitter.
 *
 * Clears the start lists, then walks the emitter list (s3d.emitter_list). An
 * emitter flagged finished (0x40000) is shut down. Others get volume,
 * doppler and pan from s3d_emitter_calc. A starting emitter either goes
 * into its group's start queue (s3d_starting_emitter_add) or starts its
 * sound effect directly with synthFXStart; a running one is checked with
 * pp_sndFXCheck() and is keyed off when its volume reaches 0 (for emitters that
 * stop when silent) or has its volume, pan, surround pan and doppler pushed
 * to the voice with s3d_fx_params_set and is added to its group's running
 * list. A fade-in counter is stepped while flag 0x100000 is set. At the end
 * pp_s3d_emitters_start() starts the queued emitters.
 *
 * ROM: 0x8001DDE0 (736 bytes)
 *
 * dc-const: 8002D90C=3E99999A   (the fade-in step, a rodata word compiled in)
 */
#include "native/types.h"
#include "native/nat_s3d.h"
#include "musyx.h"

void (pp_s3d_emitter_calc)(const Emitter *e, f32 *vol, f32 *dop, f32 *px, f32 *py, f32 *pz);

/* s3dHandle (the fade-in step is a compiled-in float). The five results of s3d_emitter_calc are locals. A call that finds
 * no listener leaves the pans as they were. */
void pp_s3dHandle(void)
{
    f32 volume = 0.0f, pan_x = 0.0f, pan_y = 0.0f, pan_z = 0.0f, doppler = 0.0f;
    Emitter *emitter;
    Emitter *next;
    pp_s3d_start_lists_clear();
    for (emitter = nat_emitter(s3d.emitter_list); emitter != NULL; emitter = next) {
        next = emitter->next;
        if (emitter->flags & 0x40000) {
            pp_s3d_emitter_shutdown(emitter);
            continue;
        }
        if (emitter->flags & 131073) {
            (pp_s3d_emitter_calc)(emitter, &volume, &doppler, &pan_x, &pan_y, &pan_z);
        }
        if (!(emitter->flags & 0x80000)) {
            if (emitter->flags & 0x20000) {
                if (volume == 0.0f && (emitter->flags & 4)) {
                    emitter->flags |= 0x80000;
                    emitter->flags &= (u32)~0x20000;
                } else if (emitter->flags & 1) {
                    if (pp_s3d_starting_emitter_add(emitter, volume, pan_x, pan_y, pan_z, doppler))
                        continue;
                } else {
                    emitter->handle = (u32)pp_synthFXStart(emitter->sound_id, 127, 64);
                    if (emitter->handle == 0xFFFFFFFFu) {
                        if (!(emitter->flags & 2)) {
                            emitter->flags |= 0x40000;
                            emitter->flags &= (u32)~0x20000;
                        } else {
                            continue;
                        }
                    }
                }
            } else {
                emitter->handle = (u32)pp_sndFXCheck(emitter->handle);
                if (emitter->handle == 0xFFFFFFFFu) {
                    if (emitter->flags & 2)
                        emitter->flags |= 0x20000;
                    else
                        emitter->flags |= 0x40000;
                }
            }
            if (emitter->handle != 0xFFFFFFFFu) {
                if (emitter->flags & 1)
                    pp_s3d_running_emitter_add(emitter, volume);
                if (volume == 0.0f && (emitter->flags & 4)) {
                    pp_synthSendKeyOff(emitter->handle);
                    emitter->handle = 0xFFFFFFFFu;
                    if (emitter->flags & 2)
                        emitter->flags |= 0x80000;
                    else
                        emitter->flags |= 0x40000;
                } else {
                    pp_s3d_fx_params_set(emitter, volume, pan_x, pan_y, pan_z, doppler);
                }
            }
            if (emitter->flags & 0x100000) {
                emitter->fade = emitter->fade + 0.3f;
                if (emitter->fade >= 1.0f)
                    emitter->flags &= (u32)~0x100000;
            }
        } else if (volume != 0.0f) {
            emitter->flags &= (u32)~0x80000;
            emitter->flags |= 0x20000;
        }
    }
    pp_s3d_emitters_start();
}
