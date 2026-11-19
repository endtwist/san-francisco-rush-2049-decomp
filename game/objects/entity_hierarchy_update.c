/*
 * entity_hierarchy_update — changes the fourth parameter of a sound handle.
 *
 * Takes the sound queue lock (queue 0x80142728), asks snd_params_set to change
 * only the w value of handle h (the x, y and z arguments are -2.0, meaning
 * unchanged), and releases the lock. snd_params_set looks the handle up with
 * snd_handle_lookup (68-byte nodes in *0x80110244, index mask 0x80146104),
 * allocates a message with snd_cmd_alloc (128 messages of 24 bytes at
 * 0x80142DD8), fills type 4 with the changed values and posts it to the queue at
 * 0x801427A8.
 *
 * ROM: 0x80091F34 (136 bytes)  entity_hierarchy_update
 * ROM: 0x80091CA4  snd_params_set
 * ROM: 0x80091BA8  snd_handle_lookup
 * ROM: 0x80091B00  snd_cmd_alloc
 *
 * Native: the three helpers are the file-local copies of the original (the handle's node is the heap record of the sound table, the
 * message a SndCmdSlot of the command pool); the lock and the queue post stay registry calls.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_snd.h"
#include "rom_calls.h"

#define NAT_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))

static void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);
void pp_entity_hierarchy_update(s32 h, f32 value);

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
        rom_osSendMesg(0x801427A8u, nat_map_n64(m), 0);
}

void pp_entity_hierarchy_update(s32 h, f32 value)
{
    rom_osRecvMesg(0x80142728u, 0, 1);
    pp_snd_params_set(h, -2.0f, -2.0f, -2.0f, value);
    rom_osSendMesg(0x80142728u, 0, 0);
}

PPRet pp_thunk_entity_hierarchy_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_hierarchy_update((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_entity_hierarchy_update = { "entity_hierarchy_update", 0x80091F34u, "if", 'v', 32, pp_thunk_entity_hierarchy_update, 'g' };
