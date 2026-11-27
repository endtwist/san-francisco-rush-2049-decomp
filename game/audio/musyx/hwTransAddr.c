/*
 * hwTransAddr — MusyX hardware layer: translates a sample data address.
 *
 * Addresses whose top byte is 0x80 or 0xB0 are returned unchanged; any other
 * address is passed through the translation callback stored at hw.addr_translate_fn.
 *
 * ROM: 0x80014CAC (72 bytes)
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx.h"


/* the top byte of a sample bank's data address word: the kernel segment (cached RAM) and the cartridge in the uncached segment are used as they
 * are, any other word is a ROM offset that becomes a PI address */
#define ADDRESS_REGION_MASK 0xFF000000u
#define REGION_KSEG0_RAM (0x80u << 24)
#define REGION_KSEG1_CART (0xB0u << 24)

u32 hwTransAddr(u32 address)
{
    u32 region;
    region = address & ADDRESS_REGION_MASK;
    if (region != REGION_KSEG0_RAM && region != REGION_KSEG1_CART) {
        address = (u32)pp_rom_addr_to_pi((s32)address);
    }
    return address;
}
