/*
 * pak_entry_alloc — takes a free entry from the pak entry table.
 *
 * Scans the 64 pointer slots at 0x8013F1F8 for a zero one, binds it to
 * the 44-byte entry at 0x8013F390 + index * 44 and returns the address of
 * the slot. If every slot is in use it returns without a value.
 *
 * ROM: 0x800C7200 (256 bytes)
 */
#include "pp_rt.h"

u32 pp_pak_entry_alloc(void);

u32 pp_pak_entry_alloc(void)
{
    {
        u32 var_a0;
        s32 var_v1;
        var_v1 = 0;
        var_a0 = 0x8013F1F8u;
loop_1:
        if (pp_ld_u32(var_a0 + 0 * 1u) == 0)
            {
                pp_st_u32(var_a0 + 0 * 1u, (u32)(var_v1 * 44) * 1u + 0x8013F390u);
                return var_a0;
            }
        if (pp_ld_u32(var_a0 + 4 * 1u) == 0)
            {
                pp_st_u32(var_a0 + 4 * 1u, (u32)(var_v1 * 44 + 44) * 1u + 0x8013F390u);
                return var_a0 + 4 * 1u;
            }
        if (pp_ld_u32(var_a0 + 8 * 1u) == 0)
            {
                pp_st_u32(var_a0 + 8 * 1u, (u32)(var_v1 * 44 + 88) * 1u + 0x8013F390u);
                return var_a0 + 8 * 1u;
            }
        if (pp_ld_u32(var_a0 + 12 * 1u) == 0)
            {
                pp_st_u32(var_a0 + 12 * 1u, (u32)(var_v1 * 44 + 132) * 1u + 0x8013F390u);
                return var_a0 + 12 * 1u;
            }
        var_v1 = var_v1 + 4;
        var_a0 = var_a0 + 16 * 1u;
        if (var_v1 == 64)
            {
                goto exhausted;
            }
        goto loop_1;
exhausted:
        ;
    }
}

PPRet pp_thunk_pak_entry_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_pak_entry_alloc();
    return r;
}
const PPPortInfo pp_info_pak_entry_alloc = { "pak_entry_alloc", 0x800C7200u, "", 'i', 32, pp_thunk_pak_entry_alloc, 'g' };
