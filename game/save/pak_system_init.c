/*
 * pak_system_init — initialises the Controller Pak system.
 *
 * Stores `mode` at 0x80144008 (the error callback the pak code calls).
 * Sets up the free list at 0x801460E0 and fills it with 64 note handles
 * (0x80144C60, 4 bytes each) pointing at the 76-byte records from
 * 0x80144DC0. For each of the four ports it initialises the note list at
 * 0x80144D60 + port * 16, clears byte 5 of the port's record and calls
 * pak_state_reset. It then creates and starts the pak thread (thread 2,
 * entry 0x8008A77C, priority 6), sets the active flag 0x8011EAE0 and runs
 * pak_insert_poll once.
 *
 * ROM: 0x800A4508 (324 bytes)
 */
#include "pp_rt.h"

void pp_pak_system_init(s32 mode);

void pp_pak_system_init(s32 mode)
{
    {
        u32 list = 0x801460E0u;
        u32 rec;
        u32 slot;
        s32 port;
        pp_st_s32(0x80144008u, mode);
        pp_st_u8(list + 0 * 1u, 1);
        pp_st_u8(list + 1 * 1u, 1);
        pp_st_s32(list + 4 * 1u, 0);
        pp_st_s32(list + 12 * 1u, 0);
        pp_st_s32(list + 8 * 1u, 0);
        rec = 0x80144DC0u;
        slot = 0x80144C60u;
        do
            {
                pp_st_u32(slot, rec);
                pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(list), pp_ai(slot), pp_ai(pp_ld_u32(list + 8 * 1u)));
                rec += 76 * 1u;
                ({ u32 _o = slot; slot += 4u; _o; });
            }
        while (rec < 0x801460C0u);
        {
            u32 l = 0x80144D60u;
            u32 c = 0x80144030u;
            for (port = 0; port < 4; port++)
                {
                    pp_st_u8(l + 0 * 1u, 1);
                    pp_st_u8(l + 1 * 1u, 1);
                    pp_st_s32(l + 8 * 1u, 0);
                    pp_st_s32(l + 12 * 1u, 0);
                    pp_st_s32(l + 4 * 1u, 0);
                    pp_st_u8(c + 5 * 1u, 0);
                    pp_call_v(0x800A3724u, "i", "pak_state_reset", 1, pp_ai((u8)port));
                    l += 16 * 1u;
                    c += 772 * 1u;
                }
        }
        pp_call_v(0x80006F30u, "iiiiii", "osCreateThread", 6, pp_ai(0x800349F0u), pp_ai(2), pp_ai(0x8008A77Cu), pp_ai(0), pp_ai(0x800329F0u), pp_ai(6));
        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x800349F0u));
        pp_st_u8(0x8011EAE0u, 1);
        pp_call_v(0x800A43FCu, "", "pak_insert_poll", 0);
    }
}

PPRet pp_thunk_pak_system_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_system_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_system_init = { "pak_system_init", 0x800A4508u, "i", 'v', 32, pp_thunk_pak_system_init, 'g' };
