/*
 * seq_public_id_new — MusyX sequencer: gives a sequence instance its public
 * id.
 *
 * Takes the next value of the 31-bit counter at seq.public_id_counter that no running
 * instance uses, stores it as the instance `slot`'s identifier and returns
 * it.
 *
 * ROM: 0x800175B4 (144 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"

u32 pp_seq_public_id_new(u32 slot);

u32 pp_seq_public_id_new(u32 slot)
{
    u32 identifier;
    s32 i;
    do {
        identifier = seq.public_id_counter++;
        seq.public_id_counter &= 2147483647u;
        for (i = 0; i < 8; i++) {
            if (seq_contexts[i].inactiveFC1 == 0 && seq_contexts[i].identifier == identifier) {
                identifier = 4294967295u;
                break;
            }
        }
    } while (identifier == 4294967295u);
    NAT_AT(seq_contexts, slot).identifier = identifier;
    return identifier;
}
