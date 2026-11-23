/*
 * pak_bytes_to_pages — converts a byte count to 256-byte pages, rounding up.
 *
 * ROM: 0x800A3508 (16 bytes)
 */
#include "pp_rt.h"

s32 pp_pak_bytes_to_pages(s32 arg0);

s32 pp_pak_bytes_to_pages(s32 arg0)
{
    {
        return (arg0 + 255) >> 8;
    }
}
