/*
 * snd_volume_set — sets the volume of a sound handle.
 *
 * Under the command lock 0x80142728 it calls snd_params_set with the volume
 * clamped to 0..1 and the other three parameters unchanged (-2.0), which posts
 * sound command 4 if the value differs from the current one.
 *
 * ROM: 0x80091E5C (216 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_snd.h"
#include "rom_calls.h"

#define NAT_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))

static void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);
void pp_snd_volume_set(s32 h, f32 opacity);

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

/* First free block of the command pool, marked busy; NULL when all 128 are busy (the same as snd_cmd_alloc.c). */
static SndCmdSlot *snd_cmd_take(void)
{
    s32 i;
    for (i = 0; i < NAT_COUNT(arr_80142DD8); i++) {
        if (arr_80142DD8[i].used == 0) {
            arr_80142DD8[i].used = 1;
            arr_80142DD8[i].id = -1;
            return &arr_80142DD8[i];
        }
    }
    return NULL;
}

static void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w)
{
    SndCmdSlot *m = NULL;
    heap_800992AC_5440 *node = snd_node_find(h);
    if (node != NULL) {
        if ((x != -2.0f && x != node->pos_x) || (y != -2.0f && y != node->pos_y) || (z != -2.0f && z != node->pos_z) ||
            (w != -2.0f && w != node->pos_w)) {
            m = snd_cmd_take();
            m->kind = 4;
            m->node = node;
            node->msg_count = (u8)(node->msg_count + 1);
            m->value = nat_f32_bits((x != -2.0f && x != node->pos_x) ? x : -2.0f);
            m->f8 = (y != -2.0f && y != node->pos_y) ? y : -2.0f;
            m->f12 = (z != -2.0f && z != node->pos_z) ? z : -2.0f;
            m->f16 = (w != -2.0f && w != node->pos_w) ? w : -2.0f;
        }
    }
    if (m != NULL)
        nat_snd_cmd_send(m);
}

void pp_snd_volume_set(s32 h, f32 opacity)
{
    nat_snd_lock_take();
    pp_snd_params_set(h, opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity), -2.0f, -2.0f, -2.0f);
    nat_snd_lock_give();
}

PPRet pp_thunk_snd_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_volume_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_snd_volume_set = { "snd_volume_set", 0x80091E5Cu, "if", 'v', 32, pp_thunk_snd_volume_set, 'g' };
