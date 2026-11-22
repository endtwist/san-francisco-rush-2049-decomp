/*
 * hwGlobalActivity — MusyX hardware layer: always returns 0; the N64 build
 * has no global hardware activity to report.
 *
 * ROM: 0x800146AC (8 bytes)
 */
#include "pp_rt.h"

s32 pp_hwGlobalActivity(void);

s32 pp_hwGlobalActivity(void)
{
    return 0;
}
