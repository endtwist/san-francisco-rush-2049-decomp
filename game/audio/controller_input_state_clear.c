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

void pp_controller_input_state_clear(void);

void pp_controller_input_state_clear(void)
{
    {
        s32 i;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497A8u), pp_ai(0), pp_ai(1));
        pp_st_s32(0x8015694Cu, pp_st_s32(0x80149784u, pp_st_s32(0x80156944u, 0)));
        for (i = 0; i < 4; i++)
            {
                pp_st_f32(0x80156958u + (u32)i * 8u + 0 * 4u, pp_st_f32(0x80156958u + (u32)i * 8u + 1 * 4u, 0.0f));
                pp_st_s32(0x80149B10u + (u32)i * 4u, 0);
                pp_st_s32(0x80143A00u + (u32)i * 4u, 0);
                pp_st_s32(0x80156978u + (u32)i * 4u, 0);
                pp_st_s32(0x80156998u + (u32)i * 4u, 0);
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497A8u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_controller_input_state_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_input_state_clear();
    return r;
}
const PPPortInfo pp_info_controller_input_state_clear = { "controller_input_state_clear", 0x800B6024u, "", 'v', 32, pp_thunk_controller_input_state_clear, 'g' };
