/*
 * hw_data_init_noop — MusyX hardware layer: empty hook called by pp_dataInit().
 *
 * ROM: 0x80014CF4 (8 bytes)
 */
#include "pp_rt.h"
void pp_dataInit(void);

void pp_hw_data_init_noop(void)
{
}

PPRet pp_thunk_hw_data_init_noop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_hw_data_init_noop();
    return r;
}
const PPPortInfo pp_info_hw_data_init_noop = { "hw_data_init_noop", 0x80014CF4u, "", 'v', 32, pp_thunk_hw_data_init_noop, 'o' };
