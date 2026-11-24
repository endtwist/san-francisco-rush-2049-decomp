/*
 * view_float_tables_reset — resets the per-view float tables.
 *
 * Sets the six floats of view_float_table_a and the six of view_float_table_b to 1.0.
 *
 * ROM: 0x800FAEE4 (108 bytes)
 */
#include "native/types.h"

void view_float_tables_reset(void)
{
    s32 i;
    for (i = 0; i < 6; i++) {
        view_float_table_a[i] = 1.0f;
        view_float_table_b[i] = 1.0f;
    }
}
