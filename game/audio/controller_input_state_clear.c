/*
 * controller_input_state_clear — clears the controller input state.
 *
 * Takes the input lock (queue 0x801497A8), zeroes any_edge (0x8015694C),
 * any_repeat (0x80149784) and any_cur (0x80156944), then for each of the four
 * pads zeroes the two floats at 0x80156958 + 8 * i and the words at 0x80149B10,
 * 0x80143A00, 0x80156978 and 0x80156998 (four entries each), and releases the
 * lock. Nothing here concerns occlusion.
 *
 * ROM: 0x800B6024 (276 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_controller_input_state_clear(void);

void pp_controller_input_state_clear(void)
{
    s32 i;

    rom_osRecvMesg(0x801497A8u, 0, 1);
    any_cur = 0;
    any_repeat = 0;
    any_edge = 0;
    /* the four f32 pairs at 0x80156958 and the four words at 0x80156978 are homed in three blocks of the model (track_801527A4, unk_801551EC, p1_cur) */
    track_801527A4.unk_0_41B4 = 0.0f;
    track_801527A4.unk_4_41B8 = 0.0f;
    for (i = 0; i < 6; i++)
        unk_801551EC.unk_1774[i] = 0.0f;
    p1_cur[0].buttons = 0;
    track_801527A4.flags_a = 0;
    unk_801551EC.unk_1794 = 0;
    unk_801551EC.unk_1798 = 0;
    for (i = 0; i < 4; i++) {
        NAT_AT(latch, i).buttons = 0;
        NAT_AT(repeat, i).buttons = 0;
        NAT_AT(unk_80156998, i) = 0;
    }
    rom_osSendMesg(0x801497A8u, 0, 0);
}

PPRet pp_thunk_controller_input_state_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_input_state_clear();
    return r;
}
const PPPortInfo pp_info_controller_input_state_clear = { "controller_input_state_clear", 0x800B6024u, "", 'v', 32, pp_thunk_controller_input_state_clear, 'g' };
