/*
 * snd_set_hooks — MusyX: installs the host's service functions.
 *
 * Copies the 32-byte table `callbacks` (eight function pointers) to
 * 0x80038000. The hardware layer calls them for: submitting the audio task
 * (0x80038000), waiting for it (04), registering and removing the frame
 * callback (08, 0C), running a DMA list (10), translating a sample address
 * (14), allocating memory (18) and freeing it (1C).
 *
 * ROM: 0x80020598 (76 bytes)
 */
#include "pp_rt.h"

void pp_snd_set_hooks(u32 callbacks);

void pp_snd_set_hooks(u32 callbacks)
{
    {
        pp_copy(0x80038000u, callbacks, 32u);
    }
}

PPRet pp_thunk_snd_set_hooks(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_set_hooks(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_set_hooks = { "snd_set_hooks", 0x80020598u, "i", 'v', 32, pp_thunk_snd_set_hooks, 'g' };
