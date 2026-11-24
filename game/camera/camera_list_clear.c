/*
 * camera_list_clear — empties the camera list.
 *
 * Clears the 30-entry camera pointer list camera_list_ptrs and its count.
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
