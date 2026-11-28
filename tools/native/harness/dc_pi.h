/*
 * dc_pi.h -- the PI of the platform layer (game/native/nat_hw.c) for the harness (dc-pre: dc_pi_prepare();).
 *
 * The PI manager's started flag is private to nat_hw.c; the original keeps it in __osPiDevMgr.active (0x8002C380), which a recorded case holds: the
 * flag is the case's word. The cartridge reads of osPiStartDma and osPiReadIo go to the platform's devices, which the boot sets (boot_os.c); the harness
 * serves them from the resources folder as the boot's devices do (boot_res.c: the bytes into the game's memory block, the word big-endian).
 */
#ifndef DC_PI_H
#define DC_PI_H
#include "native/types.h"
#include "native/nat_hw.h"
#include "native/nat_kernel_view.h"
#include "core.h"
#include <stdlib.h>

int dc_case_entry_word(u32 n64, u32 *val);            /* dc_main.c */
int boot_res_pi_read_n64(u32 rom, void *dst, u32 len);   /* game/boot/boot_res.c */

#define DC_PI_MANAGER_ACTIVE 0x8002C380u   /* __osPiDevMgr.active */

static int dc_pi_cart_read_word(uint32_t rom, uint32_t *word)
{
    u8 b[4];
    if (gc_res_cart_read(rom, b, 4) != 0) return -1;
    *word = (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
    return 0;
}
static int dc_pi_cart_read(uint32_t rom, void *dst, uint32_t len) { return boot_res_pi_read_n64(rom, dst, len); }

static void dc_pi_prepare(void)
{
    static const NatHwDevices devices = { NULL, NULL, dc_pi_cart_read, dc_pi_cart_read_word, NULL, NULL, NULL, NULL };
    u32 v;

    if (!gc_res_is_open())
        gc_res_open(getenv("RUSH_RESOURCES") != NULL ? getenv("RUSH_RESOURCES") : ".");
    nat_hw_devices_set(&devices);
    {   /* the access queue stays as the state import made it (state_native.c restores __osPiAccessQueueEnabled) */
        NatPiView pv;
        nat_hw_pi_view(&pv);
        nat_hw_pi_restore(dc_case_entry_word(DC_PI_MANAGER_ACTIVE, &v) && v != 0, pv.access_queue_made);
    }
}
#endif
