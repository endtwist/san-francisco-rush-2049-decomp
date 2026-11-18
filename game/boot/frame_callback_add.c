/*
 * frame_callback_add — adds a callback to the table of per-frame callbacks.
 *
 * The table has ten word slots at 0x801551E8. The first call (byte 0x801147C4 is 0) clears it.
 * The callback pointer goes into the first empty slot; with all ten full it is dropped. The file
 * holds a private copy of frame_callbacks_init (ROM 0x800B73E4).
 *
 * ROM: 0x800B7438 (96 bytes)  frame_callback_add
 * ROM: 0x800B73E4 (84 bytes)  frame_callbacks_init
 */
#include "pp_rt.h"
#include "state.h"

static void pp_frame_callbacks_init(void);
void pp_frame_callback_add(s32 arg0);

static /* frame_callbacks_init @ 0x800B73E4 */
void pp_frame_callbacks_init(void)
{
    {
        s32 i;
        if (LD(frame_callbacks.initialized) == 0)
            {
                ST(frame_callbacks.initialized, 1);
                for (i = 0; i < 10; i++)
                    pp_st_s32(0x801551E8u + (u32)i * 4u, 0);
            }
    }
}

/* frame_callback_add @ 0x800B7438 */
void pp_frame_callback_add(s32 arg0)
{
    {
        u32 p;
        if (LD(frame_callbacks.initialized) == 0)
            {
                pp_frame_callbacks_init();
            }
        for (p = 0x801551E8u; ; )
            {
                if (pp_ld_s32(p) == 0)
                    {
                        pp_st_s32(p, arg0);
                        break;
                    }
                ({ u32 _o = p; p += 4u; _o; });
                if (p == 0x80155210u)
                    break;
            }
    }
}

PPRet pp_thunk_frame_callback_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_callback_add((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_frame_callback_add = { "frame_callback_add", 0x800B7438u, "i", 'v', 32, pp_thunk_frame_callback_add, 'g' };
