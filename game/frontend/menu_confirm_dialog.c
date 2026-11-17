/*
 * menu_confirm_dialog — erases a profile's saved data and writes it to the pak.
 *
 * Loads the profile (profile_load; returns 0 if that fails), clears six regions of its record (140, 1292, 1548, 1644, 1668 and 1780 bytes in, of 1152, 256, 96, 24, 112 and 76 bytes), marking
 * each as changed for the pak note, then flushes the note. Returns 0 if the flush fails, otherwise raises the audio priority of the handle, flushes the pak port and returns 1.
 *
 * ROM: 0x800CD544 (412 bytes)
 */
#include "pp_rt.h"

s32 pp_menu_confirm_dialog(u32 arg0);

s32 pp_menu_confirm_dialog(u32 arg0)
{
    {
        s32 temp_s1;
        if ((s32)pp_call_i(0x800CCEFCu, "i", "profile_load", 1, pp_ai(arg0)) == 0)
            {
                return 0;
            }
        temp_s1 = pp_ld_s32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(temp_s1 + 140)), pp_ai(0), pp_ai(1152u));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai((u32)(temp_s1 + 140)), pp_ai(1152));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(temp_s1 + 1292)), pp_ai(0), pp_ai(256u));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai((u32)(temp_s1 + 1292)), pp_ai(256));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(temp_s1 + 1548)), pp_ai(0), pp_ai(96u));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai((u32)(temp_s1 + 1548)), pp_ai(96));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(temp_s1 + 1644)), pp_ai(0), pp_ai(24u));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai((u32)(temp_s1 + 1644)), pp_ai(24));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(temp_s1 + 1668)), pp_ai(0), pp_ai(112u));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai((u32)(temp_s1 + 1668)), pp_ai(112));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(temp_s1 + 1780)), pp_ai(0), pp_ai(76u));
        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai((u32)(temp_s1 + 1780)), pp_ai(76));
        if ((s8)pp_call_i(0x800A2378u, "ii", "pak_note_flush_locked", 2, pp_ai(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)), pp_ai(0)) == 0)
            {
                (s32)pp_call_i(0x800C7308u, "i", "object_render_cleanup", 1, pp_ai(arg0));
                return 0;
            }
        pp_call_v(0x80094A54u, "i", "audio_channel_priority", 1, pp_ai((u32)(s32)arg0));
        (s32)pp_call_i(0x800A21A4u, "ii", "pak_port_flush", 2, pp_ai((u32)(s32)pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 8 * 1u)) + 16 * 1u)), pp_ai(1));
        return 1;
    }
}

PPRet pp_thunk_menu_confirm_dialog(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_menu_confirm_dialog(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_confirm_dialog = { "menu_confirm_dialog", 0x800CD544u, "i", 'i', 32, pp_thunk_menu_confirm_dialog, 'g' };
