/*
 * seq_public_id_new — MusyX sequencer: gives a sequence instance its public
 * id.
 *
 * Takes the next value of the 31-bit counter at 0x8004BE84 that no running
 * instance uses, stores it as the instance `slot`'s identifier and returns
 * it.
 *
 * ROM: 0x800175B4 (144 bytes)
 */
#include "pp_rt.h"

u32 pp_seq_public_id_new(u32 slot);

u32 pp_seq_public_id_new(u32 slot)
{
    {
        u32 identifier;
        s32 i;
        do
            {
                identifier = ({ u32 _t1 = 0x8004BE84u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 1; pp_st_u32(_t1, _n); _o; });
                pp_st_u32(0x8004BE84u, pp_ld_u32(0x8004BE84u) & 2147483647u);
                for (i = 0; i < 8; i++)
                    {
                        if (pp_ld_u8(0x80043EB8u + (u32)i * 4088u + 4033 /*SequenceContext.inactiveFC1*/) == 0 && pp_ld_u32(0x80043EB8u + (u32)i * 4088u + 0 /*SequenceContext.identifier*/) == identifier)
                            {
                                identifier = 4294967295u;
                                break;
                            }
                    }
            }
        while (identifier == 4294967295u);
        pp_st_u32(0x80043EB8u + slot * 4088u + 0 /*SequenceContext.identifier*/, identifier);
        return identifier;
    }
}

PPRet pp_thunk_seq_public_id_new(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_seq_public_id_new(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_seq_public_id_new = { "seq_public_id_new", 0x800175B4u, "i", 'i', 32, pp_thunk_seq_public_id_new, 'g' };
