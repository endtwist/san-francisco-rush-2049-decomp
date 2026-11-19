/*
 * record_set_flag_8000 — sets bit 15 of the halfword at offset 2 of a record.
 *
 * Takes the record address; ORs 0x8000 into the u16 at record+2 and leaves
 * everything else alone. No return value.
 *
 * ROM: 0x8008C874 (16 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_thunk.h"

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

PPRet pp_thunk_record_set_flag_8000(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    FlagRecord rec;

    rec.unk_0 = nt_rd16(a[0].v.i);
    rec.flags = nt_rd16(a[0].v.i + 2);
    pp_record_set_flag_8000(&rec);
    nt_wr16(a[0].v.i + 2, rec.flags);
    return r;
}
const PPPortInfo pp_info_record_set_flag_8000 = { "record_set_flag_8000", 0x8008C874u, "i", 'v', 32, pp_thunk_record_set_flag_8000, 'g' };
