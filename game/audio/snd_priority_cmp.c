/*
 * snd_priority_cmp — comparator of the sound priority tree.
 *
 * Each argument is a tree node; its object pointer (+8) points to a sound node
 * whose priority is at +28. Returns the first priority minus the second.
 *
 * ROM: 0x8009539C (24 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_snd.h"
#include "native/nat.h"

s32 pp_snd_priority_cmp(SndPriorityNode *arg0, SndPriorityNode *arg1);

s32 pp_snd_priority_cmp(SndPriorityNode *arg0, SndPriorityNode *arg1)
{
    return arg0->sound->priority - arg1->sound->priority;
}
