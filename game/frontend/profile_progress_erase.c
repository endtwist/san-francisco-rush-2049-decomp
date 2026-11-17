/*
 * profile_progress_erase — erases a profile's saved data and writes it to the pak.
 *
 * Loads the profile (profile_load; returns 0 if that fails), clears six regions of its record (140, 1292, 1548, 1644, 1668 and 1780 bytes in, of 1152, 256, 96, 24, 112 and 76 bytes), marking
 * each as changed for the pak note, then flushes the note. Returns 0 if the flush fails, otherwise raises the audio priority of the handle, flushes the pak port and returns 1.
 *
 * ROM: 0x800CD544 (412 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

s32 pp_profile_progress_erase(u32 arg0);

s32 pp_profile_progress_erase(u32 arg0)
{
    {
        s32 temp_s1;
        if (profile_load(arg0) == 0)
            {
                return 0;
            }
        temp_s1 = pp_ld_s32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u));
        rom_memset(temp_s1 + 140, 0, 1152u);
        pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u), temp_s1 + 140, 1152);
        rom_memset(temp_s1 + 1292, 0, 256u);
        pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u), temp_s1 + 1292, 256);
        rom_memset(temp_s1 + 1548, 0, 96u);
        pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u), temp_s1 + 1548, 96);
        rom_memset(temp_s1 + 1644, 0, 24u);
        pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u), temp_s1 + 1644, 24);
        rom_memset(temp_s1 + 1668, 0, 112u);
        pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u), temp_s1 + 1668, 112);
        rom_memset(temp_s1 + 1780, 0, 76u);
        pak_note_mark_dirty(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u), temp_s1 + 1780, 76);
        if ((s8)pak_note_flush_locked(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u), 0) == 0)
            {
                (s32)pp_call_i(0x800C7308u, "i", "pak_note_image_release", 1, pp_ai(arg0));
                return 0;
            }
        records_remove_owner((s32)arg0);
        pak_port_flush((s32)pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)) + 16 * 1u), 1);
        return 1;
    }
}

PPRet pp_thunk_profile_progress_erase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_profile_progress_erase(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_progress_erase = { "profile_progress_erase", 0x800CD544u, "i", 'i', 32, pp_thunk_profile_progress_erase, 'g' };
