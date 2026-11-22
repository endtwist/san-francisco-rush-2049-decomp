/*
 * snd_master_volume_queue — queues a sound command that sets blend and amount.
 *
 * Takes the sound lock (0x80142728), allocates a type-10 sound command with blend
 * (clamped to 0 to 1) and amount (floored at 0) and the two small ids first and
 * second, and posts it to the sound queue at 0x801427A8. The race state's music
 * fade calls it with blend 0.0 and amount 3.0.
 *
 * ROM: 0x800C9210 (204 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
SndCmdSlot * pp_snd_cmd_alloc(void);

void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

static u32 f32_bits(f32 v)
{
    u32 b;
    memcpy(&b, &v, sizeof b);
    return b;
}

void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second)
{
    SndCmdSlot *cmd;

    rom_osRecvMesg(0x80142728u, 0, 1);
    cmd = pp_snd_cmd_alloc();
    cmd->kind = 10;
    if (blend < 0.0f)
        cmd->value = f32_bits(0.0f);
    else
        cmd->value = f32_bits(blend > 1.0f ? 1.0f : blend);
    cmd->arg08 = f32_bits(amount < 0.0f ? 0.0f : amount);
    cmd->byte0C = (s8)first;
    cmd->byte0D = (s8)second;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(cmd), 0);
}

PPRet pp_thunk_snd_master_volume_queue(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_master_volume_queue(a[0].v.f, a[1].v.f, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_snd_master_volume_queue = { "snd_master_volume_queue", 0x800C9210u, "ffii", 'v', 32, pp_thunk_snd_master_volume_queue, 'g' };
