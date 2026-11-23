/*
 * nat_sndcmd.h -- the node word of a sound command block.
 *
 * A command block (SndCmdSlot) is the message the game threads post to the sound thread. Its word at +4 (`value`) is the payload of the message:
 * a volume or a song for most commands, and for the commands that name a sound (3 start voice, 5 stop voice, 6 free sound) the sound node, as the
 * N64 address the sound thread reads back. The block keeps it in the same word the original did, so a command's state is the same.
 */
#ifndef NAT_SNDCMD_H
#define NAT_SNDCMD_H
#include "native/types.h"
#include "native/nat.h"

/* the command names the sound node `node` (opcodes 3, 5, 6) */
static inline void snd_cmd_set_node(SndCmdSlot *cmd, const heap_800992AC_5440 *node)
{
    cmd->value = nat_map_n64(node);
}

/* the sound node the command names (opcodes 3, 5, 6) */
static inline heap_800992AC_5440 *snd_cmd_node(const SndCmdSlot *cmd)
{
    return cmd->value != 0 ? (heap_800992AC_5440 *)nat_obj_at(NAT_SID_heap_800992AC_5440, cmd->value) : NULL;
}

#endif
