/*
 * dataInit — MusyX: empties the sample, curve, keymap, layer, SFX and macro
 * registries.
 *
 * Zeroes the entry counts of all six registries, clears the 512-entry macro
 * range index at 0x8003DA28, then calls hw_data_init_noop() (an empty
 * hardware hook).
 *
 * ROM: 0x80017108 (184 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_dataInit(void);

void pp_dataInit(void)
{
    {
        s32 i;
        ST(data_registry.sample_dir_count, 0);
        ST(data_registry.curve_count, 0);
        ST(data_registry.keymap_count, 0);
        ST(data_registry.layer_count, 0);
        ST(data_registry.fx_count, 0);
        ST(data_registry.macro_count, 0);
        for (i = 0; i < 512; ++i)
            {
                ST(arr_8003DA28, i, count, 0);
                ST(arr_8003DA28, i, first, 0);
            }
        hw_data_init_noop();
    }
}

PPRet pp_thunk_dataInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dataInit();
    return r;
}
const PPPortInfo pp_info_dataInit = { "dataInit", 0x80017108u, "", 'v', 32, pp_thunk_dataInit, 'g' };
