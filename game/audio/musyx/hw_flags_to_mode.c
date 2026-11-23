/*
 * hw_flags_to_mode — MusyX hardware layer: maps the init flag bits to a
 * sample cache size mode.
 *
 * 0x10000 gives 2, 0x20000 gives 3, 0x40000 gives 4, 0x80000 gives 0, and
 * none of them gives 1. The mode indexes the per-mode line count table
 * (sample_cache_lines_per_voice) used by hw_dma_init.
 *
 * ROM: 0x80014374 (76 bytes)
 */
#include "pp_rt.h"

u8 pp_hw_flags_to_mode(u32 flags);

u8 pp_hw_flags_to_mode(u32 flags)
{
    u8 result;
    if (flags & 65536) {
        result = 2;
    } else if (flags & 131072) {
        result = 3;
    } else if (flags & 262144) {
        result = 4;
    } else if (flags & 524288) {
        result = 0;
    } else {
        result = 1;
    }
    return result;
}
