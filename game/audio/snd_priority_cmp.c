/*
 * snd_priority_cmp — comparator of the sound priority tree.
 *
 * Each argument is a tree node whose sound is a sound node with a priority. Returns the first priority minus the second.
 *
 * ROM: 0x8009539C (24 bytes)
 */
#include "native/types.h"
#include "native/nat_snd.h"

s32 pp_snd_priority_cmp(SndPriorityNode *arg0, SndPriorityNode *arg1);

s32 pp_snd_priority_cmp(SndPriorityNode *arg0, SndPriorityNode *arg1)
{
    return arg0->sound->priority - arg1->sound->priority;
}
