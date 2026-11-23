/*
 * pak_free_pages — free space on a port's pak, in 256-byte pages.
 *
 * Takes the free byte count of the port's record (written by osPfsFreeBlocks) and rounds it up to pages. A port outside 0 to 3
 * returns 0.
 *
 * ROM: 0x800A35BC (48 bytes)
 */
#include "native/types.h"

u32 pp_pak_free_pages(s32 port);

u32 pp_pak_free_pages(s32 port)
{
    if (((u32)port >> 2) != 0) {   /* the four ports are 0 to 3 */
        return 0;
    }
    return (u32)(paks[port].free_bytes + 255) >> 8;
}
