/*
 * snd_start_cmd — starts a sound effect with explicit parameters and returns its
 * handle.
 *
 * Same as snd_play except for the start parameters: x is clamped to 0..1
 * (volume), y and z to -1..1 (y is the pan; the sound thread copies x, y and z
 * to the node as +36, +40, +44). Under the command lock 0x80142728 it allocates
 * a node and a command block with opcode 2, fills them (see snd_play: index and
 * other keys, mode, value, state, byte table 0x8011F5CC), sends the block to the
 * queue 0x801427A8 and returns the node's handle.
 * Static helper copies: snd_node_alloc, list_remove and list_insert_before (native/nat_sndnode.h).
 *
 * ROM: 0x800D5C90 (468 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_bits.h"
#include "native/nat_sndnode.h"
#include "rom_calls.h"
SndCmdSlot * pp_snd_cmd_alloc(void);

u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z);

u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z)
{
    SndCmdSlot *object;
    SndNode *node;
    u32 result;
    rom_osRecvMesg(0x80142728u, 0, 1);
    object = (SndCmdSlot *)nat_map_host((u32)pp_snd_cmd_alloc());
    object->kind = 2;
    object->value = value;
    node = snd_node_alloc();
    object->node = node;
    node->mode = 0;
    node->unk_34 = index;
    node->unk_38 = other;
    node->unk_1b = mode;
    node->state_s32 = 1;
    node->unk_18_u8 = 0;
    node->msg_count = 1;
    node->looped = (s8)NAT_AT(arr_8011F5CC, index);
    object->f8 = nat_clampf(x, 0.0f, 1.0f);
    object->f12 = nat_clampf(y, -1.0f, 1.0f);
    object->f16 = nat_clampf(z, -1.0f, 1.0f);
    result = node->tag;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(object), 0);
    return result;
}

PPRet pp_thunk_snd_start_cmd(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_start_cmd(a[0].v.i, a[1].v.i, a[2].v.i, (u8)a[3].v.i, a[4].v.f, a[5].v.f, a[6].v.f);
    return r;
}
const PPPortInfo pp_info_snd_start_cmd = { "snd_start_cmd", 0x800D5C90u, "iiiifff", 'i', 32, pp_thunk_snd_start_cmd, 'g' };
