/*
 * view_float_tables_reset — resets the per-view float tables.
 *
 * Sets the six floats at 0x80151510 and the six at 0x801515D8 to 1.0.
 *
 * ROM: 0x800FAEE4 (108 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void view_float_tables_reset(void);

/* view_float_tables_reset @ 0x800FAEE4 */
void view_float_tables_reset(void)
{
    s32 i;
    for (i = 0; i < 6; i++) {
        view_float_table_a[i] = 1.0f;
        view_float_table_b[i] = 1.0f;
    }
}

PPRet pp_thunk_view_float_tables_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    view_float_tables_reset();
    return r;
}
const PPPortInfo pp_info_view_float_tables_reset = { "view_float_tables_reset", 0x800FAEE4u, "", 'v', 32, pp_thunk_view_float_tables_reset, 'g' };
