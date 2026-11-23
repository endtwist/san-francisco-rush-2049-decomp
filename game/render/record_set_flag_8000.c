/*
 * record_set_flag_8000 — sets bit 15 of the halfword at offset 2 of a record.
 *
 * Takes the record address; ORs 0x8000 into the u16 at record+2 and leaves
 * everything else alone. No return value.
 *
 * ROM: 0x8008C874 (16 bytes)
 */
#include "native/types.h"

/* The head of the records this is called with: a halfword, then the flag halfword. The only caller in the tree is the battle overlay
 * (ring of effect records); nothing else about the record is read here, so only these two members are declared. */
typedef struct FlagRecord {
    u16 unk_0;
    u16 flags;
} FlagRecord;

void pp_record_set_flag_8000(FlagRecord *rec);

void pp_record_set_flag_8000(FlagRecord *rec)
{
    rec->flags = (u16)(rec->flags | 32768);
}
