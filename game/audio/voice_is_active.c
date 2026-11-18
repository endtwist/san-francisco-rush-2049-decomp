/*
 * voice_is_active — tells whether a voice id still refers to a live voice.
 *
 * The low byte of the id indexes the voice table at *0x80144C48 (24-byte
 * entries). Returns 0 for id -1 or when the entry's id (+8) differs from
 * the id. A matching entry that has been started (byte +1 non-zero) is
 * live while MusyX sndFXCheck (ROM 0x800201D0) on its handle (+16) does
 * not return -1; a matching entry not yet started counts as live.
 *
 * ROM: 0x800987E8 (120 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

s32 pp_voice_is_active(s32 id);

s32 pp_voice_is_active(s32 id)
{
    {
        u8 slot;
        u32 e;
        if (id != -1)
            {
                slot = (u8)id;
                if (id == pp_ld_s32(LD(snd_voices.table) + slot * 24u + 8 /*.id*/))
                    {
                        if (pp_ld_s8(LD(snd_voices.table) + slot * 24u + 1 /*.b1*/) != 0)
                            {
                                e = LD(snd_voices.table) + (u32)(s32)slot * 24u;
                                return sndFXCheck(LDR(heap_800A4CB8_384, e, fx_handle)) != (u32)-1;
                            }
                        return 1;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_voice_is_active(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voice_is_active((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_is_active = { "voice_is_active", 0x800987E8u, "i", 'i', 32, pp_thunk_voice_is_active, 'g' };
