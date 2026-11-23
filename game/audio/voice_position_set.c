/*
 * voice_position_set — moves a playing voice to a new position.
 *
 * Under the sound lock, looks the handle up and, if it is valid, copies the three floats at p into the voice entity's position, stores a clamped
 * to 0..1 as its near gain and b as its f36 value. A stale handle does nothing. The third argument is unused.
 *
 * ROM: 0x800BF2B8 (220 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

SndNode *pp_snd_handle_lookup(s32 h);   /* audio/snd_handle_lookup.c */

void pp_voice_position_set(s32 h, const f32 *p, s32 unused, f32 a, f32 b)
{
    SndNode *node;
    nat_snd_lock_take();
    node = pp_snd_handle_lookup(h);
    if (node != NULL) {
        VoiceEntity *c = node->camera;
        c->x = p[0];
        c->y = p[1];
        c->z = p[2];
        if (a < 0.0f)
            c->gain_near = 0.0f;
        else
            c->gain_near = a > 1.0f ? 1.0f : a;
        c->f36 = b;
    }
    nat_snd_lock_give();
}
