/*
 * profile_load — loads a player profile from its pak note.
 *
 * Takes a profile handle; returns 1 when the profile is available and 0 when it
 * is not. A handle that already has profile data returns 1 at once. Otherwise the
 * note is read (pak_note_load) and its data attached; if there is none the result
 * is 0. The data is then run through pak_note_check_repair (pass 0 and, when that
 * returns nonzero, pass 1; a zero from pass 1 after a nonzero pass 0 gives 0) and
 * the stored control config is applied with profile_ctrl_config_set.
 * When the profile name (object +20) equals the string at 0x801211CC, the CHEATS
 * menu item (cheat_menu_on) is switched on, cheat values 14, 15 and 16 are set
 * to 1 and byte 0x801148E4 is set to 1.
 *
 * ROM: 0x800CCEFC (348 bytes)
 */
#include "pp_rt.h"

s32 pp_profile_load(u32 h);

s32 pp_profile_load(u32 h)
{
    {
        u32 obj;
        u32 data;
        s32 i;
        obj = pp_ld_u32(h);
        if (pp_ld_u32(obj + 44 * 1u) != 0)
            {
                return 1;
            }
        pp_call_v(0x800A2990u, "iii", "pak_note_load", 3, pp_ai(pp_ld_u32(obj + 8 * 1u)), pp_ai(0), pp_ai((u32)pp_ld_s32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 64 * 1u)));
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(obj + 8 * 1u)) + 72 * 1u);
        if (data == 0)
            {
                return 0;
            }
        pp_st_u32(obj + 44 * 1u, data);
        if ((s32)pp_call_i(0x800C7818u, "ii", "pak_note_check_repair", 2, pp_ai(h), pp_ai(0)) && !(s32)pp_call_i(0x800C7818u, "ii", "pak_note_check_repair", 2, pp_ai(h), pp_ai(1)))
            {
                return 0;
            }
        pp_call_v(0x800CCE5Cu, "ii", "profile_ctrl_config_set", 2, pp_ai(h), pp_ai(obj + 33 * 1u));
        if ((s32)pp_call_i(0x8008AD04u, "ii", "strcmp", 2, pp_ai(obj + 20 * 1u), pp_ai(0x801211CCu)) == 0)
            {
                pp_st_s8(0x801164A1u, 1);
                for (i = 1; i < 21; i++)
                    {
                    }
                pp_st_s16(0x801164A4u + 14 * 2u, 1);
                pp_st_s16(0x801164A4u + 15 * 2u, 1);
                pp_st_s16(0x801164A4u + 16 * 2u, 1);
                pp_st_s8(0x801148E4u, 1);
            }
        return 1;
    }
}

PPRet pp_thunk_profile_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_profile_load(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_load = { "profile_load", 0x800CCEFCu, "i", 'i', 32, pp_thunk_profile_load, 'g' };
