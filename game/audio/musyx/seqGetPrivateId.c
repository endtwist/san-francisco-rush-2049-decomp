/*
 * seqGetPrivateId — MusyX sequencer: finds the running instance for a public
 * sequence id.
 *
 * Returns the index (0 to 7) of the non-free instance whose identifier
 * equals `identifier` without bit 31, with bit 31 of the argument carried
 * over to the result, or 0xFFFFFFFF if there is none.
 *
 * ROM: 0x80017644 (220 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_seqGetPrivateId(u32 identifier);

u32 pp_seqGetPrivateId(u32 identifier)
{
    {
        s32 i;
        for (i = 0; i < 8; ++i)
            {
                if (LD(arr_80043EB8, i, inactiveFC1) == 0 && LD(arr_80043EB8, i, identifier) == (identifier & 2147483647u))
                    {
                        return (identifier & 2147483648u) | (u32)i;
                    }
            }
        return 4294967295u;
    }
}

PPRet pp_thunk_seqGetPrivateId(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_seqGetPrivateId(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seqGetPrivateId = { "seqGetPrivateId", 0x80017644u, "i", 'i', 32, pp_thunk_seqGetPrivateId, 'g' };
