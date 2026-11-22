/*
 * PhysicsObjectList_Update — runs the callback of every record on the
 * effect-animation list, then updates the audio voices.
 *
 * Walks the list headed at 0x801391F0 (the records linked there by the
 * object-node initialiser); for each record whose callback at +20 is set,
 * calls it with (record, 1). The next pointer is read before the call.
 * Ends with a call to skid_marks_fade.
 *
 * Native: the list is freelist, an EffectNode chain (effect_node_pool); the callback word of a node (+20) holds the N64 address of its
 * target, a computed call that stays a registry call with the node's N64 address (the eight observed targets are units of this branch;
 * their native form is a dispatch table once they are converted, nat_dispatch.h).
 *
 * skid_marks_fade is the native function, called directly. The callback word is a ROM address and no model member holds a function pointer or
 * dispatch id yet (nat_dispatch.h lists the targets; the generator and serializer do not carry them), so the computed call stays a registry call.
 *
 * ROM: 0x800B0868 (116 bytes)
 * dc-direct: 0x800B066C=audio/skid_marks_fade.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef PhysicsObjectList_Update   /* rom_calls.h names the callers' macro; this file defines the function */
#undef skid_marks_fade             /* the converted function, called directly */

void pp_skid_marks_fade(void);

void PhysicsObjectList_Update(void);

/* PhysicsObjectList_Update @ 0x800B0868 */
void PhysicsObjectList_Update(void)
{
    EffectNode *node = freelist;
    EffectNode *next = node ? node->next : NULL;

    while (node != NULL) {
        u32 callback = node->unk_14;

        if (callback != 0)
            (void)pp_call_i(callback, "ii", "indirect", 2, pp_ai(nat_map_n64(node)), pp_ai(1));
        node = next;
        if (next != NULL)
            next = node->next;
    }
    pp_skid_marks_fade();
}

PPRet pp_thunk_PhysicsObjectList_Update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    PhysicsObjectList_Update();
    return r;
}
const PPPortInfo pp_info_PhysicsObjectList_Update = { "PhysicsObjectList_Update", 0x800B0868u, "", 'v', 32, pp_thunk_PhysicsObjectList_Update, 'g' };
