/*
 * vidGetInternalId — MusyX synth: maps a public voice id to the internal
 * voice id (the voice index is the low byte), or -1 if the id is unknown.
 *
 * ROM: 0x8001EDF4 (64 bytes)
 */
#include "native/types.h"
#include "musyx.h"


s32 pp_vidGetInternalId(u32 key)
{
    VidNode *node;
    if (key != 0xFFFFFFFFu) {
        node = pp_vid_list_find(key);
        if (node != NULL)
            return node->value;
    }
    return -1;
}
