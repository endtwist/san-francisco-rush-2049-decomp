/*
 * voice_position_set — moves a playing voice to a new position.
 *
 * Under the sound lock (0x80142728), looks the handle up and, if it is
 * valid, copies the three floats at p into the voice's position record
 * (+12, +16, +20), stores a clamped to 0..1 at +28 and b at +36. A stale
 * handle does nothing. The third argument is unused. The static helpers
 * are copies of snd_handle_lookup (ROM 0x80091BA8) and the empty
 * voice_slot_hook_noop (ROM 0x800BF01C).
 *
 * ROM: 0x800BF2B8 (220 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_snd.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

void pp_voice_position_set(s32 h, const f32 *p, s32 unused, f32 a, f32 b);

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

void pp_voice_position_set(s32 h, const f32 *p, s32 unused, f32 a, f32 b)
{
    heap_800992AC_5440 *node;
    nat_snd_lock_take();
    node = snd_node_find(h);
    if (node != NULL) {
        heap_800C84FC_2816 *c = node->camera;
        c->x_c = p[0];
        c->y_10 = p[1];
        c->z = p[2];
        if (a < 0.0f)
            c->x_1c = 0.0f;
        else
            c->x_1c = a > 1.0f ? 1.0f : a;
        c->f36 = b;
    }
    nat_snd_lock_give();
}

PPRet pp_thunk_voice_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 p[3];
    s32 i;
    for (i = 0; i < 3; i++)
        p[i] = nt_rdf(a[1].v.i + (u32)i * 4u);
    pp_voice_position_set((s32)a[0].v.i, p, (s32)a[2].v.i, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_voice_position_set = { "voice_position_set", 0x800BF2B8u, "iiiff", 'v', 32, pp_thunk_voice_position_set, 'g' };
