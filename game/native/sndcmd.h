/*
 * sndcmd.h -- the node word of a sound command block.
 *
 * A command block (SndCmdSlot) is the message the game threads post to the sound thread. Its word at +4 is the payload of the message: a volume or a
 * song for most commands (`value`), and for the commands that name a sound (3 start voice, 5 stop voice, 6 free sound) the sound node (`sound`): the
 * union of the two the original keeps in that word.
 */
#ifndef NATIVE_SNDCMD_H
#define NATIVE_SNDCMD_H
#include "native/types.h"

/* the command names the sound node `node` (opcodes 3, 5, 6) */
static inline void snd_cmd_set_node(SndCmdSlot *cmd, SndNode *node)
{
    cmd->sound = node;
}

/* the sound node the command names (opcodes 3, 5, 6) */
static inline SndNode *snd_cmd_node(const SndCmdSlot *cmd)
{
    return cmd->sound;
}

#endif
