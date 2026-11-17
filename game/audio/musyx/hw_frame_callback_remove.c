/* game/audio/musyx/hw_frame_callback_remove.c — the generated port + pp_spin() in its busy wait (final pass lane A,
 * docs/119 sec. 7): the ROM spins on a value another thread changes (lh / bgtzl self on 0x80038362, counted down by the audio thread); the generated empty
 * loop never yields. pp_spin() lets the boot kernel run the other threads; the oracle's spin= models the writer. */
#include "pp_rt.h"

void pp_hw_frame_callback_remove(void);

/* hw_frame_callback_remove @ 0x80014140: mechanically ported by port.py */
void pp_hw_frame_callback_remove(void)
{
    {
        pp_st_s16(0x80038362u, (s16)pp_ld_u16(0x80038292u));
        while (pp_ld_s16(0x80038362u) > 0)
            {
                pp_spin();   /* ROM: lh / bgtzl self on 0x80038362, counted down by the audio thread (docs/119) */
            }
        pp_call_v(pp_ld_u32(0x8003800Cu), "i", "indirect", 1, pp_ai(0x80013DECu));
    }
}

PPRet pp_thunk_hw_frame_callback_remove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_frame_callback_remove();
    return r;
}
const PPPortInfo pp_info_hw_frame_callback_remove = { "hw_frame_callback_remove", 0x80014140u, "", 'v', 32, pp_thunk_hw_frame_callback_remove, 'g' };
