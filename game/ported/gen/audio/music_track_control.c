/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : music_track_control
 *   ROM addr : 0x80095528   size: 404 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/music_track_control.c (byte-matched; lock src/blob/music_track_control.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/music_track_control.c (see docs/058). */
#include "pp_rt.h"

void pp_music_track_control(f32 value, u16 channel, s32 first, s32 second);

/* music_track_control @ 0x80095528: mechanically ported by port.py */
void pp_music_track_control(f32 value, u16 channel, s32 first, s32 second)
{
    {
        if (first)
            pp_call_v(0x80020494u, "iiii", "func_80020494", 4, pp_ai((u32)(((u8)(pp_f2i_u32((((value * 0x1.fc00000000000p+6f) * pp_ld_f32(0x80123A6Cu)))))))), pp_ai((u32)(channel)), pp_ai((u32)(1)), pp_ai((u32)(0)));
        if (second)
            pp_call_v(0x80020494u, "iiii", "func_80020494", 4, pp_ai((u32)(((u8)(pp_f2i_u32(((value * 0x1.fc00000000000p+6f))))))), pp_ai((u32)(channel)), pp_ai((u32)(0)), pp_ai((u32)(1)));
    }
}

PPRet pp_thunk_music_track_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_track_control((f32)a[0].v.f, (u16)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_music_track_control = { "music_track_control", 0x80095528u, "fiii", 'v', 32, pp_thunk_music_track_control, 'g' };
