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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_snd_set_hooks(const u8 *callbacks);

void pp_snd_set_hooks(const u8 *callbacks)
{
    snd_hook_0 = mxr_be32(callbacks + 0);
    snd_hook_1 = mxr_be32(callbacks + 4);
    hw.frame_callback_install_fn = mxr_be32(callbacks + 8);
    hw.frame_callback_remove_fn = mxr_be32(callbacks + 12);
    hw.dma_request_fn = mxr_be32(callbacks + 16);
    hw.addr_translate_fn = mxr_be32(callbacks + 20);
    hw.alloc_fn = mxr_be32(callbacks + 24);
    hw.free_fn = mxr_be32(callbacks + 28);
}

PPRet pp_thunk_snd_set_hooks(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_set_hooks(mxr_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_snd_set_hooks = { "snd_set_hooks", 0x80020598u, "i", 'v', 32, pp_thunk_snd_set_hooks, 'g' };
