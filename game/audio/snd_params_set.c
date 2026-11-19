/*
 * snd_params_set — posts sound command 4 (update parameters) for a handle.
 *
 * x, y, z and w are the new values of the node's four float parameters (+36,
 * +40, +44, +48). A value of -2.0 means "leave unchanged", and so does a value
 * equal to the current one. If at least one parameter really changes, a command
 * block with opcode 4 is allocated with the node at +20 and the four values at
 * +4..+16 (-2.0 for the unchanged ones), the node's pending-command count (+26)
 * is incremented, and the block is sent to the sound thread's queue 0x801427A8.
 * The callers take the command lock; a stale handle posts nothing.
 *
 * ROM: 0x80091CA4 (440 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_snd.h"
#include "rom_calls.h"

#define NAT_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))

void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);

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

void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w)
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
        rom_osSendMesg(0x801427A8u, nat_map_n64(m), 0);
}

PPRet pp_thunk_snd_params_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_params_set((s32)a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_snd_params_set = { "snd_params_set", 0x80091CA4u, "iffff", 'v', 32, pp_thunk_snd_params_set, 'g' };
