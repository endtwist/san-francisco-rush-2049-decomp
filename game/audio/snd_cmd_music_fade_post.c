/*
 * snd_cmd_music_fade_post — posts sound command 11 with a one-byte argument.
 *
 * Takes the command lock 0x80142728 (blocking), allocates a command block,
 * sets opcode 11 (+2) and stores (s8)arg0 at +4, gives the lock back and sends
 * the block to the sound thread's queue 0x801427A8. The sound thread's opcode 11
 * hands the byte to 0x800954A8. The callers are the audio option handlers.
 *
 * ROM: 0x800D6E00 (116 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
SndCmdSlot * pp_snd_cmd_alloc(void);

void pp_snd_cmd_music_fade_post(s32 arg0);

void pp_snd_cmd_music_fade_post(s32 arg0)
{
    SndCmdSlot *slot;
    rom_osRecvMesg(0x80142728u, 0, 1);
    slot = (SndCmdSlot *)nat_map_host((u32)pp_snd_cmd_alloc());
    slot->kind = 11;
    /* the volume is the byte at +4 of the block: the high byte of its first payload word */
    slot->value = (slot->value & 0x00FFFFFFu) | ((u32)(u8)arg0 << 24);
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(slot), 0);
}

PPRet pp_thunk_snd_cmd_music_fade_post(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_music_fade_post((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_cmd_music_fade_post = { "snd_cmd_music_fade_post", 0x800D6E00u, "i", 'v', 32, pp_thunk_snd_cmd_music_fade_post, 'g' };
