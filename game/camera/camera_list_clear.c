/*
 * camera_list_clear — empties the camera list.
 *
 * Clears the 30-entry camera pointer list at 0x8013C300 and its count at
 * 0x8013F1DC.
 *
 * ROM: 0x800BB7F4 (64 bytes)
 */
#include "native/types.h"

void camera_list_clear(void)
{
    s32 i;
    for (i = 0; i < 30; i++)
        camera_list_ptrs[i].camera = NULL;
    camera_list.count = 0;
}
