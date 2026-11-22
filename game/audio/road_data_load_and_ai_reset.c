/*
 * road_data_load_and_ai_reset — reloads the track data and clears the AI float tables.
 *
 * Calls road_data_load, then zeroes the three 6-entry f32 arrays at
 * 0x80153F28, 0x80153F48 and 0x80153F68, copies the f32 at 0x801543CC to
 * 0x80154190 and sets the s16 at 0x80154182 to -1.
 *
 * ROM: 0x800BAD58 (136 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))
#include "rom_calls.h"
void pp_road_data_load(void);

void pp_road_data_load_and_ai_reset(void);

void pp_road_data_load_and_ai_reset(void)
{
    s16 i;
    pp_road_data_load();
    for (i = 0; i < MX_COUNT(ai_steer); i++) {
        NAT_AT(ai_steer, i) = 0.0f;
        NAT_AT(ai_brake, i) = 0.0f;
        NAT_AT(ai_gas, i) = 0.0f;
    }
    unk_80154188.unk_8 = race_clock;
    unk_80154182 = -1;
}

PPRet pp_thunk_road_data_load_and_ai_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_road_data_load_and_ai_reset();
    return r;
}
const PPPortInfo pp_info_road_data_load_and_ai_reset = { "road_data_load_and_ai_reset", 0x800BAD58u, "", 'v', 32, pp_thunk_road_data_load_and_ai_reset, 'g' };
