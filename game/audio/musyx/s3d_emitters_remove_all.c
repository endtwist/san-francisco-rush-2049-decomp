/*
 * s3d_emitters_remove_all — MusyX 3D sound: removes every emitter on the
 * emitter list.
 *
 * Each emitter is removed with the sndRemoveEmitter() sequence (take the
 * engine lock if the engine is running, run s3d_emitter_shutdown, release
 * the lock).
 *
 * ROM: 0x8001D578 (72 bytes)
 */
#include "native/types.h"
#include "native/nat_s3d.h"
#include "musyx.h"


/* s3d_emitters_remove_all: removes every emitter of the list (each one's successor is read before it is unlinked) */
void pp_s3d_emitters_remove_all(void)
{
    Emitter *state;
    Emitter *next;
    state = nat_emitter(s3d.emitter_list);
    while (state != NULL) {
        next = state->next;
        pp_sndRemoveEmitter(state);
        state = next;
    }
}
