/*
 * pp_record_top_flag_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function works on the head of a record through a local type (two halfwords, host byte order, as the native record has them). The registry
 * argument is the address of the record in the image: the entry reads the two halfwords the game reads at that address, hands a local record over and
 * writes the halfwords back.
 */
#include "../tools/native/harness/n64_thunk.h"

struct FlagRecord { u16 first; u16 flags; };

void pp_record_top_flag_set(struct FlagRecord *rec);

static PPRet dc_thunk_pp_record_top_flag_set(const PPArg *a)
{
    PPRet r;
    u32 at = a[0].v.i;
    struct FlagRecord rec;

    memset(&r, 0, sizeof r);
    rec.first = nt_rd16(at);
    rec.flags = nt_rd16(at + 2);
    pp_record_top_flag_set(&rec);
    nt_wr16(at, rec.first);
    nt_wr16(at + 2, rec.flags);
    return r;
}
const PPPortInfo dc_info_pp_record_top_flag_set = { "record_top_flag_set", 0x8008C874u, "i", 'v', 32, dc_thunk_pp_record_top_flag_set, 'g' };
