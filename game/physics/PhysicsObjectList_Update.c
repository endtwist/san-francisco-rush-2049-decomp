/*
 * PhysicsObjectList_Update -- runs the callback of every record on the effect-animation list, then updates the audio voices.
 *
 * Walks the list headed at freelist (an EffectNode chain, effect_node_pool, linked by the object-node initialiser); for each record whose callback is
 * set, calls it with (record, 1). The next pointer is read before the call. Ends with a call to skid_marks_fade.
 *
 * The callback of a node is the function the unit that started the effect set (explosion, flipbook, coin, rotation, track prop, animated object):
 * an EffectNodeFn, called with (node, 1).
 *
 * ROM: 0x800B0868
 */
#include "native/types.h"

void skid_marks_fade(void);

void PhysicsObjectList_Update(void);

void PhysicsObjectList_Update(void)
{
    EffectNode *node = freelist;
    EffectNode *next = node ? node->next : NULL;

    while (node != NULL) {
        EffectNodeFn callback = node->callback;

        if (callback != NULL)
            callback(node, 1);
        node = next;
        if (next != NULL)
            next = node->next;
    }
    skid_marks_fade();
}
